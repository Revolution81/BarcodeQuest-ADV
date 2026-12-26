"""Pack four sprite sets and twenty backgrounds into indexed RGB565."""
from pathlib import Path
from subprocess import check_output
import os
os.chdir(Path(__file__).parent)
def emit(f,ctype,name,values):
    print('static const',ctype,name+'[]={',file=f)
    for i in range(0,len(values),64):print(','.join(map(str,values[i:i+64]))+',',file=f)
    print('};',file=f)
for w,h,s,folder in [(240,106,76,'BarcodeQuest-ADV/BarcodeQuestADV'),(320,137,99,'BarcodeQuest-Zero/engine')]:
 with open('../'+folder+'/worlds.h','w') as f:
  for group,count in [('guests',32),('scenery',20)]:
   data=[];pal=[]
   for i in range(count):
    if group=='guests':
     sheet=['FarmOcean','CyberJurassic'][i//16]
     x=(0,313,628,940,1254) if i<16 else (0,311,627,938,1254)
     y=(0,311,627,940,1254)
     j=i%4;k=i%16//4
     opts=f'{sheet}.png -crop {x[j+1]-x[j]}x{y[k+1]-y[k]}+{x[j]}+{y[k]} +repage -fuzz 38% -transparent #ff00ff -trim +repage -filter Lanczos -resize {s}x{s} -unsharp 0x0.6+0.9+0 -channel A -threshold 48% +channel -gravity South -background none -extent {s}x{s}'
    else:
     a,b=divmod(i,5)
     opts=(f'Worlds.png -crop 412x229+{b*418+3}+{a*235+3}' if b<4 else f'Finals.png -crop 830x464+{a%2*836+3}+{a//2*470+3}')
     opts+=f' +repage -filter Lanczos -resize {w}x{h}! -unsharp 0x0.6+0.85+0'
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
