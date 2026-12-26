"""Build indexed RGB565 assets with ImageMagick and Python."""
from pathlib import Path
from subprocess import check_output
import os
os.chdir(Path(__file__).parent)
def emit(f,ctype,name,values):
    print('static const',ctype,name+'[]={',file=f)
    for i in range(0,len(values),64):print(','.join(map(str,values[i:i+64]))+',',file=f)
    print('};',file=f)
for w,h,s,folder in [(240,106,76,'BarcodeQuest-ADV/BarcodeQuestADV'),(320,137,99,'BarcodeQuest-Zero/engine')]:
 with open('../'+folder+'/pantry.h','w') as f:
  for group,count in [('food',8),('country',4)]:
   data=[];pal=[]
   for i in range(count):
    if group=='food':
     opts=f'Pantry.png -crop 443x443+{i%4*444}+{i//4*444} +repage -fuzz 35% -transparent #ff00ff -trim +repage -filter Lanczos -resize {s}x{s} -unsharp 0x0.6+0.9+0 -channel A -threshold 48% +channel -gravity South -background none -extent {s}x{s}'
    else:
     opts=f'County.png -crop 834x468+{i%2*836+1}+{i//2*470+1} +repage -filter Lanczos -resize {w}x{h}! -unsharp 0x0.6+0.85+0'
    raw=check_output(['convert',*opts.split(),'+dither','-colors','250','-depth','8','rgba:-'])
    tab={0:0}
    for pos in range(0,len(raw),4):
     r,g,b,a=raw[pos:pos+4]
     color=max(1,(r>>3)<<11|(g>>2)<<5|(b>>3)) if a>127 else 0
     data.append(tab.setdefault(color,len(tab)))
    assert len(tab)<=256
    pal+=list(tab)+[0]*(256-len(tab))
   emit(f,'uint16_t',group+'Pal',pal)
   emit(f,'uint8_t',group+'Idx',data)
