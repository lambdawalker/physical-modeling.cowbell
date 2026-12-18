#!/bin/sh
set -eu
cd "$(dirname "$0")"
prefix="$HOME/.local/opt/foundry/usr"
export PATH="$prefix/bin:$PATH"
export C_INCLUDE_PATH="$prefix/include"
export CPLUS_INCLUDE_PATH="$prefix/include:$prefix/include/cairo"
exec make CC=x86_64-linux-gnu-gcc-15 CXX=x86_64-linux-gnu-g++-15 PKG_CONFIG=false HAVE_X11=true HAVE_CAIRO=true NOOPT=true "$@"
