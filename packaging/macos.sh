#!/usr/bin/env bash
# Run on macOS with the universal ZIP produced by the Linux job.
set -euo pipefail
cd "$(dirname "$0")/.."
v=$(cat VERSION)
stage=$(mktemp -d)
trap 'rm -rf "$stage"' EXIT
ditto -x -k "dist/Foundry-$v-macOS-universal.zip" "$stage"
app="$stage/Foundry.app"
lipo "$app/Contents/MacOS/Foundry" -verify_arch x86_64 arm64
framework="$app/Contents/Frameworks/SDL2.framework"
lipo "$framework/Versions/A/SDL2" -verify_arch x86_64 arm64
# Seal the extracted bundle with the native tools, inside out.
codesign --force --sign - "$framework"
codesign --force --sign - "$app"
codesign --verify --deep --strict "$app"
pkgbuild --component "$app" --install-location /Applications \
  --identifier music.foundry.campana --version "$v" \
  "dist/Foundry-$v-macOS-universal.pkg"
