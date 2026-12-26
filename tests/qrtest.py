import sys,types,threading,numpy as np,qrcode,ctypes as c
from PIL import Image
sys.path.insert(0,'BarcodeQuest-Zero')
from scanner import scan
class Cam:
    closed=False
    fallback=False
    @staticmethod
    def global_camera_info():return [{'Model':'usb'},{'Model':'imx219'}]
    def __init__(self,n):assert n==1
    def create_preview_configuration(self,main,**opts):
        if main['format']=='YUV420':
            assert opts['buffer_count']==2
            if Cam.fallback:raise RuntimeError('simulate older camera')
        self.main=main
        return main
    def configure(self,cfg):assert cfg['size']==((640,480) if Cam.fallback else (1920,1080))
    def set_controls(self,options):assert options['AeExposureMode']==1
    def start(self):pass
    def capture_array(self):
        w,h=self.main['size']
        target=Image.new('L',(w,h),'white')
        code=qrcode.make(value).convert('L');code.thumbnail((min(h,540)-40,)*2)
        target.paste(code,((w-code.width)//2,(h-code.height)//2))
        Cam.upright=np.asarray(target)
        sensor=Cam.upright[::-1,::-1]
        if Cam.fallback:return np.repeat(sensor[:,:,None],3,axis=2)
        raw=np.zeros((h*3//2,w+16),np.uint8)
        raw[:h,:w]=sensor
        return raw
    def close(self):Cam.closed=True
sys.modules['picamera2']=types.SimpleNamespace(Picamera2=Cam)
g=c.CDLL('BarcodeQuest-Zero/zero.so')
g.press(13)
for value,expected in [(b'1234',3),(b'1234',5)]:
    if g.state()==3:g.press(13)
    g.press(13)
    Cam.closed=False
    seen=[]
    code=scan(threading.Event(),seen.append)
    assert (seen[0]==Cam.upright[324:756:3,576:1344:3]).all()
    assert Cam.closed and code==value and g.submitCode(code,len(code)) and g.state()==expected
link=b'https://example.com/ticket?id='+b'8f3kZq71'*40  # 350 characters
g.press(27);g.press(27);g.press(27);g.press(13);g.press(13);value=link
code=scan(threading.Event(),lambda f:None)
assert code==link and g.submitCode(code,len(code)) and g.state()==3
print('QR image -> decoder -> champion and rival OK')

Cam.fallback=True
value=b'1234'
seen=[]
assert scan(threading.Event(),seen.append)==value
assert np.array_equal(seen[0],Cam.upright[::3,::3])
Cam.fallback=False
Cam.closed=False
cancel=threading.Event()
assert scan(cancel,lambda pic:cancel.set()) is None and Cam.closed
