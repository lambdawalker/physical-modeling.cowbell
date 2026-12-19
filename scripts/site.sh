#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p _site
cp docs/{index.html,style.css,guide.js} Screenshots/Viewport.png \
  Demos/{Surface-XY.wav,Surface-XY.mid,Hand-Bloom.wav,Hand-Bloom.mid,Classic-before-after.wav,Reference-bells.wav,Alternation-0-100.wav,Ensemble.wav,Materials.wav,LP-ES-15-groove.wav,Salsa-phrases.mid} \
  Source/standalone/PLAY.txt _site/
sed -i "s/@VERSION@/$(cat VERSION)/g" _site/index.html
