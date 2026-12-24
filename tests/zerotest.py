"""Plays the Zero build through a fake LCD and keypad, started with no terminal."""
import json, os, pathlib, signal, struct, subprocess, sys, tempfile, time
from PIL import Image
root=pathlib.Path(__file__).resolve().parent.parent/'BarcodeQuest-Zero'
wrapper='''
import sys,runpy
sys.path.insert(0,{root!r})
import zero_io
def query(self):
    self.w,self.h,self.xoff,self.yoff,self.bits,self.red,self.stride=320,170,0,{yoff},{bits},16,{stride}
zero_io.Screen.query=query
sys.argv=['game.py','--fb']
runpy.run_path({root!r}+'/game.py',run_name='__main__')
'''
CODES=dict(zip('1234567890',range(2,12)))|dict(zip('qwertyuiop',range(16,26)))|dict(zip('asdfghjkl',range(30,39)))|dict(zip('zxcvbnm',range(44,51)))|{'\r':28,'\x1b':1,'fn':464}
out=pathlib.Path(sys.argv[1]) if len(sys.argv)>1 else None
for bits,stride,yoff in [(16,640,0),(16,704,0),(32,1280,170)]:
    with tempfile.TemporaryDirectory() as tmp:
        tmp=pathlib.Path(tmp);lcd=tmp/'fb';pad=tmp/'pad'
        lcd.write_bytes(bytes(stride*(170+yoff)));os.mkfifo(pad)
        env=dict(os.environ,HOME=str(tmp),XDG_RUNTIME_DIR=str(tmp),LV_LINUX_FBDEV_DEVICE=str(lcd),LV_LINUX_KEYBOARD_DEVICE=str(pad),SDL_AUDIODRIVER='dummy')
        env.pop('APPLAUNCH_LINUX_FBDEV_DEVICE',None)
        keep=os.open(pad,os.O_RDWR)
        def start():
            p=subprocess.Popen([sys.executable,'-c',wrapper.format(root=str(root),bits=bits,stride=stride,yoff=yoff)],env=env,stdin=subprocess.DEVNULL,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,start_new_session=True)
            time.sleep(2.5);assert p.poll() is None,p.stdout.read().decode()
            return p
        def send(key,value):os.write(keep,struct.pack('llHHi',0,0,1,CODES[key],value)+struct.pack('llHHi',0,0,0,0,0))
        def tap(*keys):
            for k in keys:send(k,1);send(k,0);time.sleep(.12)
        def shot(name=None):
            time.sleep(.15);raw=lcd.read_bytes()[yoff*stride:]
            im=Image.frombytes('RGB',(320,170),raw,'raw','BGR;16' if bits==16 else 'BGRX',stride)
            if out and name and bits==16 and stride==640:im.resize((640,340),0).save(out/(name+'.png'))
            return im
        p=start();title=shot('title')
        assert len(title.getcolors(99999))>50
        tap('\r',*'1234','\r');profile=shot('profile')
        assert json.loads((tmp/'.barcode_quest_eclipse.json').read_text())
        tap('\r',*'321','\r');fight=shot('fight')
        def lit():
            im=shot();return [im.getpixel((x,158))[0]>200 for x in (4,111,218)]
        assert lit()==[True,False,False]
        tap('c');assert lit()==[False,True,False],lit()
        send('fn',1);tap('c');send('fn',0);assert lit()==[False,False,True]
        tap('z','z');assert lit()==[True,False,False]
        tap('a');time.sleep(.3);assert shot('hit').tobytes()!=fight.tobytes()
        time.sleep(1.8);tap('\x1b','\x1b','\x1b');assert p.poll() is None
        # two players: nothing happens until both have picked
        tap('2',*'1234','\r','\r',*'321','\r');health=lambda:shot().crop((0,9,320,17)).tobytes();full=health()
        tap('a');time.sleep(1);assert health()==full
        tap('j');time.sleep(1.8);assert health()!=full
        tap('\x1b','\x1b','\x1b');assert p.poll() is None
        tap('\x1b');assert p.wait(5)==0,p.stdout.read().decode()
        p=start();p.send_signal(signal.SIGTERM);assert p.wait(5)==0
        os.close(keep)
print('Zero screen, keypad and exit OK')
