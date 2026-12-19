#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12,<3.13"
# dependencies = ["mido>=1.3,<2", "numpy>=1.26,<3", "pedalboard>=0.9.26,<1"]
# ///
import numpy as np
import pedalboard as pb
from mido import Message, MidiFile, MidiTrack, MetaMessage
a=pb.VST3Plugin('../bin/Foundry.vst3')
rate=48000
def render(name,hits,length):
    events=[Message('note_on',note=n,velocity=v,time=t) for t,n,v in hits]
    x=a(events,length,rate,num_channels=2)
    assert np.isfinite(x).all() and .1<abs(x).max()<1
    with pb.io.AudioFile('../Demos/'+name+'.wav','w',rate,2) as f:
        f.write(x)
    return x[0]
x=render('Strokes',[(i,60+i,115) for i in range(4)]+[(4,60,115),(4.1,64,100)],5)
for i in range(5):
    y=x[i*rate:(i+1)*rate]
    print(i,abs(y).max(),abs(y[7200:]).max(),np.argmax(abs(np.fft.rfft(y))))
    if i in (1,3,4): assert abs(y[7200:]).max()<.001
    else: assert abs(y[7200:]).max()>.002
# Two bars of eighth notes, quarter note = 100 bpm
pattern=[116,0,68,80,111,0,78,0,118,0,72,83,112,0,76,85]
hits=[(i*.3,60 if i%4==0 else 61,v) for i,v in enumerate(pattern*2) if v]
render('Campana',hits,10)
mid=MidiFile(ticks_per_beat=480)
track=MidiTrack([MetaMessage('set_tempo',tempo=600000)])
mid.tracks.append(track)
last=0
for t,n,v in hits:
    tick=round(t*800)
    track.append(Message('note_on',note=n,velocity=v,time=tick-last))
    track.append(Message('note_off',note=n,time=100))
    last=tick+100
track.append(MetaMessage('end_of_track',time=7680-last))
mid.save('../Demos/Campana.mid')
