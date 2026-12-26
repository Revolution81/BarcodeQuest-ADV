"""Synthetic EAN-13 labels at the new resolution and the previous sampling rate."""
import sys, threading
import numpy as np
from PIL import Image, ImageFilter
sys.path.insert(0, 'BarcodeQuest-Zero')
from scanner import decode, read_frame

bits = '10101000110011101001011100011010001101010011101010111001011100101110010111010011101001010000101'
expected = b'5449000000996'
cancel = threading.Event()


def label(scale, angle, dark, light, blur, offset):
    bars = Image.fromarray(np.array([[dark if c == '1' else light for c in bits]], dtype=np.uint8))
    bars = bars.resize((95*scale, 60*scale), Image.Resampling.NEAREST)
    im = Image.new('L', (1536,864), light)
    im.paste(bars, ((1536-bars.width)//2, (864-bars.height)//2+offset))
    return im.rotate(angle, Image.Resampling.BICUBIC, fillcolor=light).filter(ImageFilter.GaussianBlur(blur))


cases = [(2,0,20,225,.55,0), (2,14,18,85,.6,0), (3,-24,28,210,.9,0),
         (2,90,20,210,.55,0), (2,0,25,210,.55,225), (5,0,62,102,1.5,0)]
old = new = 0
for case in cases:
    im = label(*case)
    # Same scene at 640 px across, padded to the former 4:3 frame.
    small = Image.new('L', (640,480), case[3])
    small.paste(im.resize((640,360), Image.Resampling.LANCZOS), (0,60))
    old += decode(np.asarray(small.convert('RGB'))) == expected
    frame = np.asarray(im)
    result = read_frame(frame,0,cancel) or read_frame(frame,1,cancel)
    assert result == expected, (case, result)
    new += 1
assert not read_frame(np.zeros((864,1536),np.uint8),1,cancel)
print(f'EAN-13 synthetic frames: {new}/{len(cases)} recovered, {old}/{len(cases)} at 640 pixels')

# A horizontal scan through only half of either slanted EAN can look like UPC-E.
for bits, expected, angle in [
    ('10100011010001101011001100011010111001001110101010111010010111001101100100100011011001010000101', b'1001054942826', 33),
    ('10100011010011001001000100010110100001001110101010111001011011001000100111010010111001100110101', b'1017934027941', -34),
]:
    frame = np.asarray(label(3,angle,35,175,.8,30))
    assert read_frame(frame,0,cancel) == expected
print('Angled EAN-13 regression checks passed')
