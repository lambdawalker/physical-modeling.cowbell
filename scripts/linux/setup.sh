#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
set -euo pipefail
packages=(build-essential git pkg-config python3 python3-pil python3-fonttools fonts-dejavu-core
          libsdl2-dev libasound2-dev libx11-dev libcairo2-dev libx11-xcb-dev libxext-dev
          libxrandr-dev libgl1-mesa-dev libegl1-mesa-dev)
case "${1:-}" in
    --install)
        root=()
        if (( EUID != 0 )); then root=(sudo); fi
        "${root[@]}" apt-get update
        "${root[@]}" apt-get install -y "${packages[@]}"
        ;;
    "") printf 'Ubuntu/Debian packages\n  %s\nRun %s --install to install them.\n' "${packages[*]}" "$0" ;;
    *) echo "Usage: $0 [--install]" >&2; exit 2 ;;
esac
