import sys,types,threading,numpy as np,qrcode,ctypes as c
from PIL import Image
sys.path.insert(0,'BarcodeQuest-Zero')
from scanner import scan
class Cam:
    closed=False
    @staticmethod
    def global_camera_info():return [{'Model':'usb'},{'Model':'imx219'}]
    def __init__(self,n):assert n==1
    def create_preview_configuration(self,main):return main
    def configure(self,cfg):assert cfg['size']==(640,480)
    def start(self):pass
    def capture_array(self):
        target=Image.new('RGB',(640,480),'white')
        code=qrcode.make(value).convert('RGB');code.thumbnail((430,430));target.paste(code,(90,25))
        Cam.upright=np.asarray(target)
        return Cam.upright[::-1,::-1]  # as the real camera is mounted
    def close(self):Cam.closed=True
sys.modules['picamera2']=types.SimpleNamespace(Picamera2=Cam)
g=c.CDLL('BarcodeQuest-Zero/zero.so')
g.press(13)
for value,expected in [(b'1234',3),(b'1234',5)]:
    if g.state()==3:g.press(13)
    g.press(13)
    seen=[]
    code=scan(threading.Event(),seen.append)
    assert (seen[0]==Cam.upright).all()
    assert Cam.closed and code==value and g.submitCode(code,len(code)) and g.state()==expected
link=b'https://example.com/ticket?id='+b'8f3kZq71'*40  # 350 characters
g.press(27);g.press(27);g.press(27);g.press(13);g.press(13);value=link
code=scan(threading.Event(),lambda f:None)
assert code==link and g.submitCode(code,len(code)) and g.state()==3
print('QR image -> decoder -> champion and rival OK')
