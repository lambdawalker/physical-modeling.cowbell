#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../Source"
unset C_INCLUDE_PATH CPLUS_INCLUDE_PATH MAKEFLAGS
for multi in 0 1; do
  make -j2 PORTABLE_UI=1 BUILD_DIR_SUFFIX=-win MULTI="$multi" DPF_BUILD_DIR="build-win-$multi" DPF_TARGET_DIR=../bin/windows \
    CC=x86_64-w64-mingw32-gcc-posix CXX=x86_64-w64-mingw32-g++-posix AR=x86_64-w64-mingw32-ar \
    PKG_CONFIG=false NOOPT=true LDFLAGS=-static vst3
done
