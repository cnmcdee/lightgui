#!/bin/bash
# install-ubuntu.sh — build lightgui (LightGUI) on Ubuntu 24.04 LTS (noble).
# Tested 2026-11-28 in LXC container lightgui-ubuntu (Ubuntu 24.04.5 LTS, amd64).
# Run as root (or prefix the apt commands with sudo) on a fresh system.
# Result: clean build, lightgui binary produced, gtk+-3.0 3.24.41.
# Gotcha: none — the plain one-line install from the README works as-is on
# a fresh minimal Ubuntu 24.04. No backports flag or extra step was needed.
set -e
export DEBIAN_FRONTEND=noninteractive
apt-get update
apt-get upgrade -y
apt-get install -y git build-essential pkg-config libgtk-3-dev glade cmake gdb xvfb python3
git clone https://github.com/cnmcdee/lightgui.git
cd lightgui
make
ls -l lightgui
