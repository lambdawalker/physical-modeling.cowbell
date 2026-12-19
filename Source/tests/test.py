#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12,<3.13"
# dependencies = ["mido>=1.3,<2", "numpy>=1.26,<3", "pedalboard>=0.9.26,<1"]
# ///
import pedalboard as pb, numpy as np, wave
from mido import Message
a=pb.VST3Plugin('../bin/Foundry.vst3')
print(a.is_instrument,flush=True)
for rate in (44100,48000,96000):
    notes=[Message('note_on',note=60,velocity=v,time=t) for t,v in [(0,115),(.75,60),(1,115),(1.375,90),(1.5,70),(1.75,127)]]
    x=a(notes,3,rate,num_channels=2)
    print(rate,x.shape,np.max(abs(x)),np.max(abs(x[:,-1000:])),flush=True)
    assert np.isfinite(x).all() and .1<np.max(abs(x))<=1
    if rate==48000:
        with wave.open('../Demos/Foundry.wav','wb') as w:
            w.setparams((2,2,rate,0,'NONE','NONE'))
            w.writeframes((x.T*32767).astype('<i2').tobytes())
