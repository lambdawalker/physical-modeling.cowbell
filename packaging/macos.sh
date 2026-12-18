#!/usr/bin/env bash
# Run on macOS with the universal ZIP produced by the Linux job.
set -euo pipefail
cd "$(dirname "$0")/.."
v=$(cat VERSION)
stage=$(mktemp -d)
trap 'rm -rf "$stage"' EXIT
ditto -x -k "dist/Foundry-$v-macOS-universal.zip" "$stage"
app="$stage/Foundry.app"
lipo -verify_arch x86_64 arm64 "$app/Contents/MacOS/Foundry"
codesign --verify --deep --strict "$app"
pkgbuild --component "$app" --install-location /Applications \
  --identifier music.foundry.campana --version "$v" \
  "dist/Foundry-$v-macOS-universal.pkg"
