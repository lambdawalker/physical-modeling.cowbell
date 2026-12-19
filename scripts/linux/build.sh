#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
set -euo pipefail
cd "$(dirname "$0")/../.."
target="${1:-app}"
case "$target" in
    app|vst3|all|tests) ;;
    *) echo "Usage: $0 [app|vst3|all|tests]" >&2; exit 2 ;;
esac
modules=(Source/vendor/{pulso/common,pulso/art,bgfx})
if [[ "$target" == all || "$target" == vst3 ]]; then
    modules+=(Source/DPF Source/vendor/{bx,bimg})
fi
if git rev-parse --is-inside-work-tree >/dev/null 2>&1; then
    git submodule update --init --recursive --depth 1 -- "${modules[@]}"
fi
common=Source/vendor/pulso/common
app=Source/standalone
if [[ "$target" != vst3 ]]; then
    uv run --python 3.12 --with pillow==13.0.0 --with fonttools==4.69.1 "$common/tools/generate_includes.py" . --out "$app"
fi
if [[ "$target" == tests ]]; then
    exec ./scripts/test.sh
fi
if [[ "$target" == app || "$target" == all ]]; then
    if ! pkg-config --exists sdl2 alsa x11; then
        echo "Missing SDL2, ALSA or X11 development files. See scripts/linux/setup.sh" >&2
        exit 1
    fi
    read -ra cflags <<< "$(pkg-config --cflags sdl2 alsa x11)"
    read -ra libs <<< "$(pkg-config --libs sdl2 alsa x11)"
    mkdir -p "$app/out"
    "${CXX:-g++}" -std=c++20 -O2 -ISource -I"$common/include" "${cflags[@]}" \
        "$app/main.cpp" "$common/src/file_drag.cpp" "${libs[@]}" -pthread -o "$app/out/Foundry"
    echo "Built $app/out/Foundry"
fi
if [[ "$target" == vst3 || "$target" == all ]]; then
    make -C Source -j"${JOBS:-2}" vst3
    make -C Source -j"${JOBS:-2}" MULTI=1 vst3
    uv run scripts/check-vst3.py bin
    echo "Built bin/Foundry.vst3 and bin/FoundryMulti.vst3"
fi
