"""Product barcodes through a simulated soft lens. Fails if a wrong code is ever returned.
Blur is the width of the blur disc in thin bars. Ordinary readers stop near 2."""
import sys, threading, time
import numpy as np
sys.path.insert(0, 'BarcodeQuest-Zero')
import scanner

L = '0001101 0011001 0010011 0111101 0100011 0110001 0101111 0111011 0110111 0001011'.split()
R = [''.join('10'[int(c)] for c in s) for s in L]
G = [s[::-1] for s in R]
ORDER = 'LLLLLL LLGLGG LLGGLG LLGGGL LGLLGG LGGLLG LGGGLL LGLGLG LGLGGL LGGLGL'.split()
CURVE = np.interp(np.arange(65536), scanner._x, scanner._y) / 257


SHORT = 'GGGLLL GGLGLL GGLLGL GGLLLG GLGGLL GLLGGL GLLLGG GLGLGL GLGLLG GLLGLG'.split()


def expand(d):
    """The 13 digits behind a six digit UPC-E, as on small soda cans."""
    a = '0' + {'0': d[:2]+'00000'+d[2:5], '1': d[:2]+'10000'+d[2:5], '2': d[:2]+'20000'+d[2:5],
               '3': d[:3]+'00000'+d[3:5], '4': d[:4]+'00000'+d[4]}.get(d[5], d[:5]+'0000'+d[5])
    return '0' + a + str(-sum(int(c)*(1 if i % 2 else 3) for i, c in enumerate(a)) % 10)


def bars(code):
    if len(code) == 6:
        return '101' + ''.join((L if p == 'L' else G)[int(c)] for p, c in zip(SHORT[int(expand(code)[-1])], code)) + '010101'
    left = ''.join((L if p == 'L' else G)[int(c)] for p, c in zip(ORDER[int(code[0])], code[1:7]))
    return '101' + left + '01010' + ''.join(R[int(c)] for c in code[7:]) + '101'


def photo(rng, code, pixels, blur, angle):
    """Blur in real light, then the camera's brightness curve, then noise."""
    h, w = 540, 960
    y, x = np.mgrid[0:2*h, 0:2*w].astype(np.float32) / 2
    x, y = x-w/2-rng.uniform(-9, 9), y-h/2-rng.uniform(-9, 9)
    t = np.radians(angle)
    bits = np.array([int(c) for c in bars(code)])
    n = len(bits)
    u, v = (x*np.cos(t)+y*np.sin(t))/pixels + n/2, (y*np.cos(t)-x*np.sin(t))/pixels
    k = np.floor(u).astype(int)
    im = np.where((k >= 0) & (k < n) & (abs(v) < 30) & (bits[k.clip(0, n-1)] > 0), 9., 110.)
    im = np.where((abs(u-n/2) > n/2+10) | (abs(v) > 42), 110+40*np.sin(u*.21)*np.cos(v*.17), im)
    n = max(1, int(np.ceil(blur*pixels)))  # blur disc radius
    b, a = np.mgrid[-n:n+1, -n:n+1]
    disc = np.clip(blur*pixels+.5-np.hypot(a, b), 0.01*(a*b == 0)*(a+b == 0), 1)
    kernel = np.zeros_like(im)
    kernel[:2*n+1, :2*n+1] = disc/disc.sum()
    im = np.fft.irfft2(np.fft.rfft2(im)*np.fft.rfft2(np.roll(kernel, (-n, -n), (0, 1))), im.shape)
    im = im.reshape(h, 2, w, 2).mean((1, 3)) + np.linspace(-9, 9, w)
    return np.clip(CURVE[(im.clip(0, 255)*257).astype(int)] + rng.normal(0, 3, im.shape), 0, 255).astype(np.uint8)


def make(rng):
    code = '0'*int(rng.random() < .7) + ''.join(map(str, rng.integers(0, 10, 12)))
    code = code[:12]
    return code + str(-sum(int(c)*(3 if i % 2 else 1) for i, c in enumerate(code)) % 10)


cancel = threading.Event()
rng = np.random.default_rng(8)
good = total = 0
began = time.time()
for pixels in (1.7, 2.4, 3.3, 4.2):
    for blur in (0, 1.5, 2.5, 3.5, 4.2):
        for angle in (0, 12, 90, 177):
            code = make(rng)
            reader = scanner.Reader()
            got = b''
            for _ in range(3):
                got = got or reader.read(photo(rng, code, pixels, blur, angle), cancel)
            assert got in (b'', code.encode()), (got, code, pixels, blur, angle)
            total += 1
            good += bool(got)
print(f'Soft lens: {good}/{total} product labels read, none wrong ({(time.time()-began)/total:.2f}s each)')
assert good >= total*.93

good = total = 0
for pixels in (2, 2.8, 4):
    for blur in (0, 2, 3, 3.8):
        for angle in (0, 90):
            code = ''.join(map(str, rng.integers(0, 10, 6)))
            reader = scanner.Reader()
            got = b''
            for _ in range(3):
                got = got or reader.read(photo(rng, code, pixels, blur, angle), cancel)
            assert got in (b'', expand(code).encode()), (got, code, pixels, blur, angle)
            total += 1
            good += bool(got)
print(f'Short codes: {good}/{total} read, none wrong')
assert good >= total*.9

# EAN-8 still comes from the ordinary reader, and must be seen twice.
bits = '1010011001001001101111010100011010101001110101000010001001110010101'
frame = np.full((540, 960), 210, np.uint8)
frame[180:360, 300:300+67*5] = np.repeat(np.where(np.array(list(bits)) == '1', 30, 210), 5)
reader = scanner.Reader()
seen = [reader.read(frame, cancel) for _ in range(3)]
assert not seen[0] and seen[-1] == b'12345670', seen

# Lookalike stripes must never become a fighter.
for _ in range(60):
    wide = rng.integers(3, 9)
    stripes = np.repeat(rng.integers(0, 2, 95), wide)
    frame = np.full((540, 960), 200, np.uint8)
    frame[150:390, 480-len(stripes)//2:480-len(stripes)//2+len(stripes)] = 200-160*stripes
    assert not scanner.read_blurred(frame)[1]
assert not scanner.Reader().read(np.zeros((1080, 1920), np.uint8), cancel)
print('EAN-8, stripes and empty view OK')
