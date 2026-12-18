#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
set -euo pipefail
cd "$(dirname "$0")/../.."
app=Source/standalone/out/Foundry
if [[ ! -x "$app" ]] || [[ -n "$(find Source -type f \( -name '*.cpp' -o -name '*.hpp' -o -name '*.inc' \) -newer "$app" -print -quit)" ]]; then
    ./scripts/linux/build.sh app
fi
exec "$app" "$@"
