from pathlib import Path
import os
from PIL import ImageFont

def write_include(name, data):
    tmp=Path(name+'.'+str(os.getpid())+'.tmp')
    tmp.write_text(data)
    tmp.replace(name)

write_include('voice.inc','struct MidiEvent {unsigned frame,size; unsigned char data[3];};\n#include "Engine.hpp"\nusing Foundry=Engine;\n')
s=Path('../Scene.hpp').read_text()
write_include('mesh.inc',s[s.index('namespace foundry'):s.index('// One offscreen')]+'}\n')
# Embed only the Latin glyphs the panel uses. The app rasterizes these
# outlines at the current drawable resolution, without a system font dependency.
from fontTools import subset
from io import BytesIO
import logging
logging.getLogger("fontTools.subset").setLevel(logging.ERROR)
atlas=Path('font.'+str(os.getpid())+'.tmp')
with atlas.open('w') as f:
    for name,style in [('regularFont',''),('heavyFont','-Bold'),('monoFont','Mono-Bold')]:
        font=ImageFont.truetype('DejaVuSans'+style+'.ttf',16)
        opts=subset.Options()
        opts.hinting=False
        face=subset.load_font(font.path,opts)
        sub=subset.Subsetter(options=opts)
        sub.populate(unicodes=range(32,127))
        sub.subset(face)
        buf=BytesIO()
        face.save(buf)
        print('static const unsigned char '+name+'[]={'+','.join(map(str,buf.getvalue()))+'};',file=f)
atlas.replace('font.inc')
