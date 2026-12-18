#!/bin/sh
set -eu
cd "$(dirname "$0")"
mkdir -p out
"${CXX:-g++}" -std=c++20 -O2 -I.. -I../standalone ../tests/strike-test.cpp -o out/strike-test
out/strike-test > out/strike.f32
python3 - <<'PY'
import wave,array,pathlib
x=array.array('f',pathlib.Path('out/strike.f32').read_bytes())
assert len(x)==12*48000
for name,frames in [('Mallet-comparison',x)]+[(f'Variation-{v}',x[i*192000:(i+1)*192000]) for i,v in enumerate((0,35,85))]:
    with wave.open('../../Demos/'+name+'.wav','wb') as f:
        f.setparams((1,2,48000,0,'NONE','NONE'))
        f.writeframes(array.array('h',(round(v*32767) for v in frames)).tobytes())
PY
