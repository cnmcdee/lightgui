#!/bin/bash
# Visual regression harness for the C LightGUI widgets — one command:
#   tools/visreg/run.sh [--threshold PCT]
# Rebuilds all 547 widget examples, re-renders them under Xvfb, diffs each
# screenshot against its golden in tools/visreg/golden/ (ImageMagick RMSE),
# and writes tools/visreg/report/report.txt (+ report.tsv, shots/).
# Exit code 0 only when every widget PASSes. See README.md.
set -u
cd "$(dirname "$0")"
exec python3 visreg.py "$@"
