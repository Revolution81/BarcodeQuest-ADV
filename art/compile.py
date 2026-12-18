from subprocess import check_output
from pathlib import Path
import os
os.chdir(Path(__file__).parent)
for w in [240,320]:
 with open(('../BarcodeQuest-ADV/BarcodeQuestADV/' if w==240 else '../BarcodeQuest-Zero/engine/')+'art%d.h'%w,'w') as f:
  for n,paths in [('keep',['Keep%d.png'%w]+['floor%d-%d.png'%(w,i) for i in range(4)]),('beast',['b%d-%d.png'%(w,i) for i in range(8)])]:
   data=b''.join(check_output(['convert',p,'-depth','8','rgba:-']) for p in paths)
   f.write('static const unsigned short '+n+'[]={\n')
   for i in range(0,len(data),4):
    r,g,b,a=data[i:i+4]
    c=(r>>3)<<11|(g>>2)<<5|(b>>3)
    f.write(str(max(1,c) if a else 0)+',')
    if i%96==92:f.write('\n')
   f.write('};\n')
