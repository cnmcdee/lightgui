#!/usr/bin/env python3
"""Visual regression harness for the C LightGUI widgets.

Re-renders every widget example in examples/*.cpp exactly the way the
cdoc.lightgui.com docs sweep did (see /opt/lightgui-docs/build_all.py and
shoot.py, whose logic this reuses): g++ -std=c++17 -O2 with the widget
include paths, run under Xvfb :97, screenshot the "<name> - XFrame demo"
window with ImageMagick `import`, then diff each new screenshot against
its golden in golden/ with `compare -metric RMSE`.

Usage:
    python3 visreg.py [--only build|shoot|diff] [--threshold PCT]
                      [--golden DIR] [--display :97]
    tools/visreg/run.sh            # one-command full run (see run.sh)

Outputs (tools/visreg/report/):
    report.txt   human-readable per-widget PASS/FAIL + summary counts
    report.tsv   machine-readable: name, status, diff_pct, note
    shots/       the freshly rendered screenshots for this run

Exit code 0 only when every widget PASSes; otherwise 1.
"""
import argparse
import os
import re
import subprocess
import sys
import time
from concurrent.futures import ThreadPoolExecutor

from PIL import Image

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
HERE = os.path.dirname(os.path.abspath(__file__))
EXAMPLES = os.path.join(REPO, "examples")
GOLDEN_DEFAULT = os.path.join(HERE, "golden")
BUILD = os.path.join(HERE, "build")
REPORT_DIR = os.path.join(HERE, "report")
SHOTS = os.path.join(REPORT_DIR, "shots")
INC = ["-I" + os.path.join(REPO, "widgets", "components"),
       "-I" + os.path.join(REPO, "widgets")]

# RMSE (normalised, as a percentage of full scale) at or below which a
# widget counts as unchanged. Screenshots differ by a few pixels run to
# run from font rendering / anti-aliasing, so an exact-match threshold
# would false-positive on a clean tree. Tuned Dec 2, 2026: a clean-tree
# full run peaked well below this value (see report.txt for the observed
# max); a one-pixel-visible draw change scores far above it.
DEFAULT_THRESHOLD = 0.5
DISPLAY = ":97"
NPROC = min(8, os.cpu_count() or 4)

# Widgets whose render depends on the wall clock, so no golden can match
# them except when run in the same minute/day the golden was shot:
#   TTimeEdit  defaults to the current time (proven Dec 2, 2026: two shots
#              65 s apart differ by 1.23% RMSE, the same magnitude as the
#              golden diff of 1.33%)
#   TDateEdit  defaults to today's date (TDateEdit.h, time/localtime)
#   TCalendar  preloads today's real date (TCalendar.h, time/localtime)
# They are still shot and diffed, and the RMSE is recorded, but the result
# is SKIP (not gated) instead of FAIL, so a clean tree exits 0. A gross
# regression in one still shows up as a large RMSE in the SKIP row.
TIME_DEPENDENT = frozenset({"TTimeEdit", "TDateEdit", "TCalendar"})

# Transient XOpenDisplay failures make a shot EXITED now and then (the docs
# sweep hit the same flakes and needed a retry pass); retry a failed shot
# this many times before declaring it a failure.
SHOT_RETRIES = 3


def log(msg):
    print("[visreg %s] %s" % (time.strftime("%H:%M:%S"), msg), flush=True)


def widget_names():
    return sorted(f[:-4] for f in os.listdir(EXAMPLES) if f.endswith(".cpp"))


# ---------------------------------------------------------------- build
def build_one(name):
    src = os.path.join(EXAMPLES, name + ".cpp")
    out = os.path.join(BUILD, name)
    r = subprocess.run(["g++", "-std=c++17", "-O2"] + INC + [src, "-lX11", "-o", out],
                       capture_output=True, text=True, timeout=300)
    if r.returncode != 0:
        return (name, False, (r.stderr or "")[-2000:])
    return (name, True, "")


def build_all(names):
    os.makedirs(BUILD, exist_ok=True)
    results = {}
    with ThreadPoolExecutor(max_workers=NPROC) as ex:
        for name, ok, err in ex.map(build_one, names):
            results[name] = (ok, err)
            if not ok:
                log("BUILDFAIL %s" % name)
    ok = sum(1 for v in results.values() if v[0])
    log("built %d/%d" % (ok, len(names)))
    return results


# ---------------------------------------------------------------- shoot
def xvfb_ensure(display):
    sock = "/tmp/.X11-unix/X" + display.lstrip(":").split(".")[0]
    if os.path.exists(sock):
        return
    log("starting Xvfb %s" % display)
    subprocess.Popen(["Xvfb", display, "-screen", "0", "1024x768x24"],
                     stdout=open("/tmp/visreg-xvfb.log", "w"),
                     stderr=subprocess.STDOUT)
    for _ in range(50):
        if os.path.exists(sock):
            break
        time.sleep(0.1)


def run_x(*a, timeout=15):
    env = dict(os.environ, DISPLAY=DISPLAY)
    return subprocess.run(*a, capture_output=True, text=True, timeout=timeout, env=env)


def is_all_black(path):
    try:
        h = Image.open(path).convert("L").histogram()
        return h[0] > 470000
    except Exception:
        return False


def shoot_one(name):
    binp = os.path.join(BUILD, name)
    if not os.path.exists(binp):
        return "NOBIN"
    env = dict(os.environ, DISPLAY=DISPLAY)
    p = subprocess.Popen([binp], env=env,
                         stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    wid = None
    try:
        for _ in range(200):
            if p.poll() is not None:
                break
            r = run_x(["xdotool", "search", "--name", "%s - XFrame demo" % name], timeout=5)
            if r.stdout.strip():
                wid = r.stdout.strip().split()[0]
                break
            time.sleep(0.02)
        if wid is None:
            return "MISS" if p.poll() is None else "EXITED"
        time.sleep(0.5)
        out = os.path.join(SHOTS, name + ".png")
        r = run_x(["import", "-window", str(wid), out], timeout=15)
        if not os.path.exists(out) or os.path.getsize(out) == 0:
            return "SHOTFAIL"
        if is_all_black(out):
            # Per-window capture sometimes returns black for a drawn
            # window; fall back to a root capture cropped to the window.
            g = run_x(["xdotool", "getwindowgeometry", str(wid)], timeout=5).stdout
            m = re.search(r"Position:\s*(\d+),(\d+).*?Geometry:\s*(\d+)x(\d+)", g, re.S)
            if not m:
                return "SHOTFAIL"
            x, y, w, h = m.groups()
            run_x(["import", "-window", "root", "-crop",
                   "%sx%s+%s+%s" % (w, h, x, y), out], timeout=15)
            if not os.path.exists(out) or os.path.getsize(out) == 0 or is_all_black(out):
                return "SHOTFAIL"
        return "OK"
    finally:
        try:
            if p.poll() is None:
                p.kill()
            p.wait(timeout=5)
        except Exception:
            pass


def shoot_all(names, built):
    global DISPLAY
    os.makedirs(SHOTS, exist_ok=True)
    xvfb_ensure(DISPLAY)
    results = {}
    retries = {}
    for i, name in enumerate(names):
        if not built.get(name, (False, ""))[0]:
            results[name] = "BUILDFAIL"
            continue
        st = shoot_one(name)
        tries = 1
        while st != "OK" and tries < SHOT_RETRIES:
            tries += 1
            time.sleep(0.5)
            st = shoot_one(name)
        results[name] = st
        retries[name] = tries - 1
        if st != "OK":
            log("SHOT %s %s (after %d tries)" % (st, name, tries))
        elif tries > 1:
            log("SHOT OK %s (after %d tries)" % (name, tries))
        if (i + 1) % 100 == 0:
            log("shot %d/%d" % (i + 1, len(names)))
    ok = sum(1 for v in results.values() if v == "OK")
    log("shot %d/%d" % (ok, len(names)))
    return results, retries


# ----------------------------------------------------------------- diff
def rmse_pct(golden, new):
    """Normalised RMSE between two PNGs, as a percentage (0-100).

    Returns (pct, note). Size mismatch is a real difference: resize the
    new shot to the golden size so a number is still produced, and note it.
    """
    note = ""
    try:
        gs = Image.open(golden).size
        ns = Image.open(new).size
    except Exception as e:
        return None, "unreadable: %s" % e
    target = new
    if gs != ns:
        note = "size-mismatch golden=%sx%s new=%sx%s" % (gs[0], gs[1], ns[0], ns[1])
        target = new + ".resized.png"
        subprocess.run(["convert", new, "-resize", "%sx%s!" % gs, target],
                       capture_output=True, timeout=60)
    r = subprocess.run(["compare", "-metric", "RMSE", golden, target, "null:"],
                       capture_output=True, text=True, timeout=60)
    m = re.search(r"\(([\d.]+)\)", r.stderr or "")
    if not m:
        return None, "compare failed: %s" % ((r.stderr or r.stdout or "")[:200])
    return float(m.group(1)) * 100.0, note


def diff_all(names, golden_dir, shot_results, threshold, retries=None):
    rows = []  # (name, status, pct, note)
    retries = retries or {}
    for name in names:
        shot = shot_results.get(name, "NOBIN")
        if shot == "BUILDFAIL":
            rows.append((name, "BUILDFAIL", None, "example did not build"))
            continue
        if shot != "OK":
            rows.append((name, "SHOTFAIL", None, "shoot status %s" % shot))
            continue
        golden = os.path.join(golden_dir, name + ".png")
        if not os.path.exists(golden):
            rows.append((name, "NOGOLDEN", None, "no golden screenshot"))
            continue
        new = os.path.join(SHOTS, name + ".png")
        pct, note = rmse_pct(golden, new)
        if retries.get(name):
            note = (note + "; " if note else "") + "shot retried %dx" % retries[name]
        if pct is None:
            rows.append((name, "FAIL", None, note))
        elif note.startswith("size-mismatch"):
            rows.append((name, "FAIL", pct, note))
        elif name in TIME_DEPENDENT:
            rows.append((name, "SKIP", pct,
                         "time-dependent render; RMSE recorded, not gated"
                         + ("; " + note if note else "")))
        elif pct <= threshold:
            rows.append((name, "PASS", pct, note))
        else:
            rows.append((name, "FAIL", pct, note))
    return rows


# --------------------------------------------------------------- report
def write_report(rows, threshold, golden_dir, head):
    os.makedirs(REPORT_DIR, exist_ok=True)
    from collections import Counter
    tally = Counter(r[1] for r in rows)
    passed = [r for r in rows if r[1] == "PASS"]
    max_pass = max((r[2] for r in passed if r[2] is not None), default=None)
    fails = [r for r in rows if r[1] not in ("PASS", "SKIP")]
    lines = []
    lines.append("LightGUI visual regression report")
    lines.append("generated: %s UTC" % time.strftime("%Y-%m-%d %H:%M:%S", time.gmtime()))
    lines.append("repo HEAD: %s" % head)
    lines.append("golden dir: %s" % golden_dir)
    lines.append("threshold: RMSE <= %.3f%% counts as PASS" % threshold)
    lines.append("")
    lines.append("summary: %d total, %d PASS, %d SKIP, %d FAIL" % (
        len(rows), tally.get("PASS", 0), tally.get("SKIP", 0), len(fails)))
    for st in sorted(tally):
        if st != "PASS":
            lines.append("  %s: %d" % (st, tally[st]))
    if max_pass is not None:
        lines.append("max RMSE among PASS: %.4f%%" % max_pass)
    lines.append("")
    lines.append("FAILURES (%d):" % len(fails))
    for name, st, pct, note in fails:
        lines.append("  FAIL %-28s %-9s %s %s" % (
            name, st,
            ("RMSE=%.4f%%" % pct) if pct is not None else "",
            note))
    lines.append("")
    lines.append("PER-WIDGET RESULTS:")
    for name, st, pct, note in rows:
        lines.append("%-28s %-9s %s %s" % (
            name, st,
            ("RMSE=%.4f%%" % pct) if pct is not None else "",
            note))
    with open(os.path.join(REPORT_DIR, "report.txt"), "w") as f:
        f.write("\n".join(lines) + "\n")
    with open(os.path.join(REPORT_DIR, "report.tsv"), "w") as f:
        f.write("name\tstatus\tdiff_pct\tnote\n")
        for name, st, pct, note in rows:
            f.write("%s\t%s\t%s\t%s\n" % (
                name, st, ("%.4f" % pct) if pct is not None else "", note))
    return tally


def main():
    global DISPLAY
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--only", choices=["build", "shoot", "diff", "all"], default="all")
    ap.add_argument("--threshold", type=float, default=DEFAULT_THRESHOLD,
                    help="max RMSE percent counting as PASS (default 0.5)")
    ap.add_argument("--golden", default=os.environ.get("VISREG_GOLDEN_DIR", GOLDEN_DEFAULT))
    ap.add_argument("--display", default=os.environ.get("VISREG_DISPLAY", DISPLAY))
    args = ap.parse_args()
    DISPLAY = args.display

    head = subprocess.run(["git", "-C", REPO, "rev-parse", "--short", "HEAD"],
                          capture_output=True, text=True).stdout.strip() or "unknown"
    names = widget_names()
    log("widgets: %d, HEAD %s, threshold %.3f%%" % (len(names), head, args.threshold))

    built = {}
    if args.only in ("build", "all"):
        built = build_all(names)
    else:
        # Reuse binaries from a previous run.
        built = {n: (os.path.exists(os.path.join(BUILD, n)), "") for n in names}

    shot = {}
    retries = {}
    if args.only in ("shoot", "all"):
        shot, retries = shoot_all(names, built)
    else:
        shot = {n: ("OK" if os.path.exists(os.path.join(SHOTS, n + ".png")) else "NOBIN")
                for n in names}
        # Preserve BUILDFAIL markers from the build stage when re-diffing.
        for n in names:
            if not built.get(n, (True, ""))[0]:
                shot[n] = "BUILDFAIL"

    if args.only in ("diff", "all"):
        rows = diff_all(names, args.golden, shot, args.threshold, retries)
        tally = write_report(rows, args.threshold, args.golden, head)
        log("PASS %d / %d, SKIP %d, FAIL %d (report: %s)" % (
            tally.get("PASS", 0), len(rows), tally.get("SKIP", 0),
            len(rows) - tally.get("PASS", 0) - tally.get("SKIP", 0),
            os.path.join(REPORT_DIR, "report.txt")))
        return 0 if all(r[1] in ("PASS", "SKIP") for r in rows) else 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
