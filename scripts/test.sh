#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../Source"
mkdir -p build
for name in cc studio strike surface kit player parameters gesture panel canvas reference; do
  "${CXX:-g++}" -std=c++20 -O2 -I. -Istandalone "tests/$name-test.cpp" -o "build/$name-test"
  "build/$name-test" fit1.txt > /dev/null
done
