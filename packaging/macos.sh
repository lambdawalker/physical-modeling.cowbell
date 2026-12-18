#!/usr/bin/env bash
# Run on macOS with the portable app ZIP and generated editor includes.
set -euo pipefail
cd "$(dirname "$0")/.."
v=$(cat VERSION)
stage=$(mktemp -d)
trap 'rm -rf "$stage"' EXIT
installer="$stage/disk/Install Foundry.app"
payload="$installer/Contents/Resources/Payload"
mkdir -p "$payload" "$installer/Contents/MacOS"
ditto -x -k "dist/Foundry-$v-macOS-universal.zip" "$stage/portable"
mv "$stage/portable/Foundry.app" "$payload/"
app="$payload/Foundry.app"
lipo "$app/Contents/MacOS/Foundry" -verify_arch x86_64 arm64
framework="$app/Contents/Frameworks/SDL2.framework"
lipo "$framework/Versions/A/SDL2" -verify_arch x86_64 arm64
codesign --force --sign - "$framework"
codesign --force --sign - "$app"
codesign --verify --deep --strict "$app"

export MACOSX_DEPLOYMENT_TARGET=11.0
for arch in arm64 x86_64; do
  for multi in 0 1; do
    make -C Source -j3 vst3 PORTABLE_UI=1 MULTI="$multi" NOOPT=true \
      CC=clang CXX=clang++ CFLAGS="-arch $arch" CXXFLAGS="-arch $arch" \
      BUILD_DIR_SUFFIX="-$arch" DPF_TARGET_DIR="../bin/$arch"
  done
  swiftc -O -target "$arch-apple-macosx11.0" packaging/Installer.swift -o "$stage/setup-$arch"
done
for name in Foundry FoundryMulti; do
  bundle="$payload/$name.vst3"
  ditto "bin/arm64/$name.vst3" "$bundle"
  binary="$bundle/Contents/MacOS/$name"
  lipo -create bin/{arm64,x86_64}/"$name.vst3/Contents/MacOS/$name" -output "$binary"
  lipo "$binary" -verify_arch x86_64 arm64
  plutil -replace CFBundleVersion -string "$v" "$bundle/Contents/Info.plist"
  plutil -replace CFBundleIdentifier -string "music.foundry.$name.vst3" "$bundle/Contents/Info.plist"
  codesign --force --sign - "$bundle"
  codesign --verify --strict "$bundle"
done
lipo -create "$stage"/setup-{arm64,x86_64} -output "$installer/Contents/MacOS/Setup"
plist="$installer/Contents/Info.plist"
plutil -create xml1 "$plist"
plutil -insert CFBundleIdentifier -string music.foundry.setup "$plist"
plutil -insert CFBundleName -string "Install Foundry" "$plist"
plutil -insert CFBundleExecutable -string Setup "$plist"
plutil -insert CFBundlePackageType -string APPL "$plist"
plutil -insert CFBundleVersion -string "$v" "$plist"
codesign --force --sign - "$installer"
codesign --verify --deep --strict "$installer"
hdiutil create -quiet -ov -volname "Foundry $v" -srcfolder "$stage/disk" -format UDZO \
  "dist/Foundry-$v-macOS-universal.dmg"
