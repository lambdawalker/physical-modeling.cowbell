#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12,<3.13"
# dependencies = ["mido>=1.3,<2", "numpy>=1.26,<3", "pedalboard>=0.9.26,<1"]
# ///
from mido import MidiFile,MidiTrack,Message,MetaMessage
from pedalboard import VST3Plugin
import wave,numpy as np
p=VST3Plugin('../bin/Foundry.vst3')
notes=[]
mid=MidiFile(ticks_per_beat=480)
track=MidiTrack([MetaMessage('set_tempo',tempo=500000)])
mid.tracks.append(track)
for j in range(6):
 n=54+j
 for typ,dt in [('note_on',0),('note_off',.05)]:
    notes.append(Message(typ,note=n,velocity=112,time=j*4+dt))
    track.append(Message(typ,note=n,velocity=112,time=48 if dt else (3792 if j else 0)))
track.append(MetaMessage('end_of_track',time=3792))
mid.save('../Demos/Salsa-phrases.mid')
x=p(notes,24.5,48000,num_channels=2)
assert np.isfinite(x).all()
for j in range(6):
 a=x[0,j*192000:(j+1)*192000]
 print(j, np.max(abs(a)),np.max(abs(a[-24000:])),flush=True)
 assert np.max(abs(a[-24000:]))>.01
with wave.open('../Demos/Salsa-phrases.wav','wb') as f:
 f.setparams((2,2,48000,0,'NONE','NONE'))
 f.writeframes((x.T*32767).astype('<i2').tobytes())
