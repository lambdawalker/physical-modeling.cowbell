#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.10"
# dependencies = []
# ///
import array, pathlib, subprocess, wave
source=pathlib.Path(__file__).resolve().parent
out=source.parent.parent/'Demos'
raw=subprocess.check_output([source/'out/compare'])
assert len(raw)==6*4*48000*4
samples=array.array('f',raw)
audio=array.array('h',(round(s*32767) for s in samples))
names=['Original','LP206A','LP205','LP229','LP204A','LP228']
def save(name,data):
    with wave.open(str(out/(name+'.wav')),'wb') as f:
        f.setparams((1,2,48000,0,'NONE','NONE'))
        f.writeframes(data.tobytes())
save('Profiles',audio)
for i,name in enumerate(names):save(name,audio[i*192000:(i+1)*192000])
