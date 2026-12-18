#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
set -euo pipefail
cd "$(dirname "$0")/../.."
./scripts/linux/build.sh tests
if [[ "${1:-}" == --smoke ]]; then
    SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy ./scripts/linux/run.sh --test
fi
