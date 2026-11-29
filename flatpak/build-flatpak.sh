#!/bin/bash
# Build the LightGUI (C) Flatpak and a single-file bundle.
# Run from the repo root:  bash flatpak/build-flatpak.sh
# Outputs: LightGUI.flatpak (single-file bundle) in the repo root.
set -e
cd "$(dirname "$0")/.."
MANIFEST=flatpak/com.hotconfig.LightGUI.yaml
APP_ID=com.hotconfig.LightGUI
BUILD_DIR=${BUILD_DIR:-/tmp/flatpak-build-lightgui}
REPO_DIR=${REPO_DIR:-/tmp/flatpak-repo-lightgui}
flatpak-builder --force-clean --repo="$REPO_DIR" "$BUILD_DIR" "$MANIFEST"
flatpak build-bundle "$REPO_DIR" LightGUI.flatpak "$APP_ID" --runtime-repo=https://dl.flathub.org/repo/flathub.flatpakrepo
ls -lh LightGUI.flatpak
