#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
v=$(cat VERSION)
[[ $v =~ ^[0-9]+\.[0-9]+\.[0-9]+$ ]]
deps=${DEPS:-/tmp/stand}
mkdir -p dist
for suffix in Windows-x64.zip Linux-x64.tar.gz macOS-universal.zip; do
  cp "Downloads/Foundry-$suffix" "dist/Foundry-$v-$suffix"
done
makensis -V2 "-DVERSION=$v" "-DSDL_DLL=$(realpath "$deps/win/SDL2.dll")" packaging/windows.nsi

root=$(mktemp -d)
trap 'rm -rf "$root"' EXIT
chmod 755 "$root"
mkdir -p "$root"/{DEBIAN,usr/lib/foundry-cowbell/vst3,usr/share/doc/foundry}
install -m755 packaging/debian/{config,postinst,postrm} "$root/DEBIAN/"
install -m644 packaging/debian/templates "$root/DEBIAN/"
cat > "$root/DEBIAN/control" <<CONTROL
Package: foundry-cowbell
Version: $v
Section: sound
Priority: optional
Architecture: amd64
Maintainer: Foundry contributors <100535891+lambdawalker@users.noreply.github.com>
Depends: debconf, libc6, libstdc++6, libgcc-s1, libasound2t64 | libasound2, libx11-6, libx11-xcb1, libxcb1, libxext6, libxrandr2, libcairo2
Description: Foundry physical modeling cowbell instrument
 Standalone application and stereo and multi-output VST3 plug-ins.
CONTROL
mkdir -p "$root/usr/bin"
install -Dm755 Source/standalone/out/Foundry "$root/usr/lib/foundry-cowbell/Foundry"
install -Dm644 "$deps/linux/libSDL2-2.0.so" "$root/usr/lib/foundry-cowbell/libSDL2-2.0.so.0"
ln -s ../lib/foundry-cowbell/Foundry "$root/usr/bin/foundry"
install -Dm644 packaging/foundry.desktop "$root/usr/share/applications/foundry.desktop"
cp -r bin/{Foundry,FoundryMulti}.vst3 "$root/usr/lib/foundry-cowbell/vst3/"
cp Source/{fit1.txt,calibrate.py,standalone/PLAY.txt} "$root/usr/share/doc/foundry/"
notices="$root/usr/share/doc/foundry/copyright"
cat Source/standalone/out/Foundry.app/Contents/Resources/Notices.txt > "$notices"
for license in Source/DPF/LICENSE Source/DPF/dgl/src/pugl-upstream/COPYING Source/vendor/{bx,bgfx,bimg}/LICENSE; do
  printf '\n%s\n' "$license" >> "$notices"
  cat "$license" >> "$notices"
done
dpkg-deb --root-owner-group --build "$root" "dist/Foundry-${v}-Linux-amd64.deb"
python3 -m zipfile -c "dist/Foundry-$v-Linux-VST3.zip" bin/{Foundry,FoundryMulti}.vst3 "$notices" Source/{fit1.txt,calibrate.py,standalone/PLAY.txt}
