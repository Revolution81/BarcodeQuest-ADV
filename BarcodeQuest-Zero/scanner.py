"""IMX219 scanner. The lens has a fixed focus and is very soft up close, so this
uses full sensor detail from farther back and blurry.h for blurred product bars."""
from concurrent.futures import ThreadPoolExecutor
import ctypes as C
import pathlib
import threading
import time
import numpy as np

_lock = threading.Lock()  # one camera owner during fast cancel and retry
_lib = None
PHOTO = pathlib.Path.home() / 'barcodequest-scan.png'

# Undo the camera's brightness curve (Raspberry Pi's imx219 tuning), because
# lens blur mixes real light, not the adjusted pixel values.
_x = [0,1024,2048,3072,4096,5120,6144,7168,8192,9216,10240,11264,12288,13312,14336,15360,16384,
      18432,20480,22528,24576,26624,28672,30720,32768,36864,40960,45056,49152,53248,57344,61440,65535]
_y = [0,5040,9338,12356,15312,18051,20790,23193,25744,27942,30035,32005,33975,35815,37600,39168,40642,
      43379,45749,47753,49621,51253,52698,53796,54876,57012,58656,59954,61183,62355,63419,64476,65535]
LINEAR = (np.interp(np.arange(256)*257, _y, _x) / 257).astype(np.float32)


def reader():
    global _lib
    if _lib is None:
        from build_zero import build
        lib = C.CDLL(str(build()))
        lib.readBlurry.restype = C.c_float
        lib.readBlurry.argtypes = [C.c_void_p, C.c_int, C.c_char_p, C.POINTER(C.c_float)]
        _lib = lib
    return _lib


def decode(frame):
    """Ordinary reader for sharp codes. Returns (text, needs a second look)."""
    try:
        import zxingcpp as zx
    except ImportError:
        from pyzbar.pyzbar import decode as zbar, ZBarSymbol as Z
        # ZBar reports UPC-A and UPC-E as EAN13 here. Do not add them to the list:
        # they would come back as 12 or 8 digits and summon different fighters.
        kinds = [Z.EAN13, Z.EAN8, Z.CODE128, Z.CODE39, Z.CODE93, Z.I25, Z.CODABAR, Z.QRCODE]
        found = [(f.data, f.type) for f in zbar(frame, symbols=kinds)]
    else:
        found = [(f.bytes, f.format.name) for f in zx.read_barcodes(frame)]
    for data, kind in found:
        if data:
            return data, kind not in ('QRCODE', 'QRCode', 'DataMatrix', 'Aztec', 'PDF417')
    return b'', False


def strip(gray, angle, shift, half, step=1):
    """Average brightness across the bars along one line through the label."""
    h, w = gray.shape
    c, s = np.cos(angle), np.sin(angle)
    u = np.arange(-min(400, w//2-1), min(400, w//2-1), step, dtype=np.float32)
    v = np.arange(shift-half, shift+half+1, dtype=np.float32)[:, None]
    x = np.rint(w/2 + u*c - v*s).astype(np.int32)
    y = np.rint(h/2 + u*s + v*c).astype(np.int32)
    keep = ((y[[0, -1]] >= 0) & (y[[0, -1]] < h) & (x[[0, -1]] >= 0) & (x[[0, -1]] < w)).all(axis=0)
    return LINEAR[gray[y[:, keep], x[:, keep]]].mean(axis=0)


def tilt(gray):
    """Angle of the bars near the middle."""
    h, w = gray.shape
    a = gray[h//2-150:h//2+150, w//2-240:w//2+240]
    a = a.reshape(100, 3, 160, 3).mean((1, 3), dtype=np.float32)
    dx = a[1:-1, 2:] - a[1:-1, :-2]
    dy = a[2:, 1:-1] - a[:-2, 1:-1]
    xx, yy, xy = (dx*dx).sum(), (dy*dy).sum(), (dx*dy).sum()
    angle = 0.
    if xx+yy > 1 and np.hypot(xx-yy, 2*xy) > .25*(xx+yy):
        angle = .5*np.arctan2(2*xy, xx-yy)
    # Package art throws that off. The bars are sharpest along the true angle.
    def crisp(t):
        p = strip(gray, t, 0, 16)
        p = p[len(p)//2-110:len(p)//2+110]
        d = p[4:] - p[:-4]
        return (d*d).mean()
    for spread, count in ((.3, 13), (.04, 5)):
        angle = max((angle+t for t in np.linspace(-spread, spread, count)), key=crisp)
    return angle


def read_blurred(gray, cancel=None):
    """Returns (code, sure). Sure means two strips of the label agree."""
    lib = reader()
    votes = {}
    angle = tilt(gray)
    turned = False
    for shift in (0, -36, 36):
        line = np.ascontiguousarray(strip(gray, angle, shift, 16))
        for flip in ((turned,) if votes else (False, True)):
            if cancel is not None and cancel.is_set():
                return b'', False
            p = np.ascontiguousarray(line[::-1]) if flip else line
            code = C.create_string_buffer(14)
            info = (C.c_float*4)()
            error = lib.readBlurry(p.ctypes.data, len(p), code, info)
            # The best match must be good, and clearly better than the runner-up.
            if error < .11 and error < .86*info[0]:
                code = code.value
                votes[code] = votes.get(code, 0) + 1
                turned = flip
                if votes[code] == 2:
                    return code, True
                break
    return (next(iter(votes)), False) if len(votes) == 1 else (b'', False)


class Reader:
    """Uncertain codes only count when a later frame gives the same answer."""
    def __init__(self):
        self.attempt = 0
        self.maybe = b''
        self.age = 0
        self.count = 0

    def confirm(self, code, need):
        if code != self.maybe or self.age > 5:
            self.maybe, self.count = code, 0
        self.age = 0
        self.count += 1
        return code if self.count >= need else b''

    def read(self, gray, cancel):
        h, w = gray.shape
        self.attempt += 1
        self.age += 1
        # Middle of the picture at full detail, then the whole picture for big codes.
        near = np.ascontiguousarray(gray[h//2-min(270, h//2):h//2+min(270, h//2), w//2-min(480, w//2):w//2+min(480, w//2)])
        code, check = decode(near)
        if not code and self.attempt % 2 and w > 960:
            code, check = decode(np.ascontiguousarray(gray[::2, ::2]))
        if (check or not code) and not cancel.is_set():
            # Half of a soft label can look like a different short code to the
            # ordinary reader, so the blur reader has the last word.
            other, sure = read_blurred(near, cancel)
            if other and other != code:
                code, check = (other, not sure) if sure or not code else (b'', False)
            elif other:
                check = False  # both readers agree
            elif code:
                return self.confirm(code, 3)
        return self.confirm(code, 2) if code and check else code


def open_camera(factory, index):
    # 1920x1080 is unscaled sensor detail. Older camera stacks fall back to RGB.
    for size, fmt in [((1920, 1080), 'YUV420'), ((640, 480), 'RGB888')]:
        cam = factory(index)
        try:
            options = {'buffer_count': 2} if fmt == 'YUV420' else {}
            cam.configure(cam.create_preview_configuration(
                main={'size': size, 'format': fmt}, **options))
            try:  # short exposure against hand shake, and no artificial sharpening
                cam.set_controls({'AeExposureMode': 1, 'Sharpness': 0.0})
            except Exception as exc:
                print('Camera controls:', exc)
            cam.start()
            return cam, size, fmt
        except Exception as exc:
            cam.close()
            if fmt == 'RGB888':
                raise
            print('High-resolution preview unavailable:', exc)


def scan(cancel, preview):
    from picamera2 import Picamera2
    with _lock:
        if cancel.is_set():
            return None
        cameras = Picamera2.global_camera_info()
        index = next((i for i, c in enumerate(cameras)
                      if 'imx219' in str(c).lower()), None)
        if index is None:
            raise RuntimeError('Built-in IMX219 not detected')
        cam, (width, height), fmt = open_camera(Picamera2, index)
        try:
            with ThreadPoolExecutor(max_workers=1) as worker:
                return capture(cam, width, height, fmt, worker, cancel, preview)
        finally:
            cam.close()


def keep_photo(gray):
    """Leave the last unreadable view on the device so it can be looked at."""
    try:
        import pygame as pg
        h, w = gray.shape
        view = np.repeat(gray[h//2-min(270, h//2):h//2+min(270, h//2), w//2-min(480, w//2):w//2+min(480, w//2), None], 3, axis=2)
        pg.image.save(pg.image.frombuffer(view.tobytes(), view.shape[1::-1], 'RGB'), str(PHOTO))
        print('No code found. Last view saved in', PHOTO)
    except Exception as exc:
        print('Could not save the last view:', exc)


def capture(cam, width, height, fmt, worker, cancel, preview):
    pending = None
    gray = None
    codes = Reader()
    began = time.monotonic()
    while not cancel.is_set() and time.monotonic() < began + 45:
        raw = cam.capture_array()
        if cancel.is_set():
            break
        # Skip chroma rows and stride padding. The camera is upside down.
        gray = raw[:height, :width] if fmt == 'YUV420' else raw[:, :, 1]
        gray = gray[::-1, ::-1]
        # Show a zoomed view of the middle, so the code is held far enough
        # away for the lens and still looks big on the small screen.
        if fmt == 'YUV420':
            y, x = (height-432)//2, (width-768)//2
            preview(np.ascontiguousarray(gray[y:y+432:3, x:x+768:3]))
        else:
            preview(np.ascontiguousarray(gray[::3, ::3]))
        # Only one decoder job can own a frame. Drop stale frames rather
        # than accumulating a queue while the user moves the camera.
        if cancel.is_set():
            break
        if pending is not None and pending.done():
            code = pending.result()
            if code:
                return code
            pending = None
        if pending is None:
            pending = worker.submit(codes.read, gray, cancel)
        cancel.wait(0.055)
    if gray is not None and time.monotonic() > began + 4:
        keep_photo(gray)
    return None
