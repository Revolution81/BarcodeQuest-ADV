"""Native IMX219 scanner. Keep a single owner during fast cancel and retry."""
from concurrent.futures import ThreadPoolExecutor
import threading
import time
import numpy as np

_lock = threading.Lock()

def decode(frame):
    try:
        import zxingcpp
    except ImportError:
        from pyzbar.pyzbar import decode as zbar
        found = zbar(frame)
        return found[0].data if found else b''
    found = zxingcpp.read_barcodes(frame)
    return found[0].bytes if found else b''


def enhance(band):
    """Increase local edge contrast across upright bars, with saturating arithmetic."""
    data = band.astype(np.int16)
    middle = data[:, 2:-2]
    edges = (2 * middle - data[:, :-4] - data[:, 4:]) // 2
    np.add(middle, edges, out=middle)
    return data.clip(0, 255).astype(np.uint8)


def straighten(gray):
    """Sample across slanted bars using the dominant gradient in the aim area."""
    h, w = gray.shape
    area = gray[h//3:2*h//3, w//4:3*w//4].astype(np.float32)
    dx = area[1:-1:3, 2::3] - area[1:-1:3, :-2:3]
    dy = area[2::3, 1:-1:3] - area[:-2:3, 1:-1:3]
    xx, yy, xy = (dx*dx).sum(), (dy*dy).sum(), (dx*dy).sum()
    # Ignore flat scenes, square patterns and near-horizontal scan lines.
    if np.hypot(xx-yy, 2*xy) < 0.45*(xx+yy) or xx+yy < 1:
        return None
    angle = 0.5*np.arctan2(2*xy, xx-yy)
    if abs(angle) < .14 or min(w, h) < 100:
        return None
    # A thin strip limits both interpolation cost and temporary allocations.
    length = int(min((w-70)/max(abs(np.cos(angle)), .01),
                     (h-70)/max(abs(np.sin(angle)), .01)) / 2)
    u = np.arange(-length, length, dtype=np.float32)
    v = np.arange(-32, 33, dtype=np.float32)[:, None]
    x = (w/2 + u*np.cos(angle) - v*np.sin(angle)).round().astype(np.int32)
    y = (h/2 + u*np.sin(angle) + v*np.cos(angle)).round().astype(np.int32)
    return gray[y, x]


def recover_product(strip):
    """Try horizontal deblurring only on the label near the aiming brackets."""
    h, w = strip.shape
    # Average neighboring scan lines, avoiding text above and below the bars.
    rows = np.linspace(5, h-6, 7, dtype=int)
    profiles = np.stack([strip[y-4:y+5].mean(axis=0) for y in rows])
    if np.ptp(profiles) < 16:
        return b''
    # Small 1D Wiener filters at several blur widths. Keep memory independent
    # of frame height and avoid amplification at frequencies lost to blur.
    n = 1 << (w+63).bit_length()
    padded = np.pad(profiles, ((0,0),(32,n-w-32)), mode='edge')
    spectrum = np.fft.rfft(padded)
    freq = -2 * np.pi**2 * np.fft.rfftfreq(n)**2
    bands = []
    for sigma in (1.2, 1.9, 2.8, 4.1, 5.8, 8.0):
        transfer = np.exp(freq * sigma**2)
        restored = np.fft.irfft(spectrum * (transfer/(transfer**2+.002)), n)
        # Use local black and white levels so a shadow across a package
        # doesn't shift every transition. Retain the quiet space at the ends.
        signals = restored[:,32:32+w]
        block = round(20*sigma)
        groups = np.pad(signals, ((0,0),(0,-w % block)), mode='edge').reshape(len(rows),-1,block)
        low = np.pad(groups.min(axis=2), ((0,0),(1,1)), mode='edge')
        high = np.pad(groups.max(axis=2), ((0,0),(1,1)), mode='edge')
        black = np.minimum(np.minimum(low[:,:-2],low[:,2:]),low[:,1:-1])
        white = np.maximum(np.maximum(high[:,:-2],high[:,2:]),high[:,1:-1])
        threshold = np.repeat((black+white)*.5,block,axis=1)[:,:w]
        bands.append(np.where(signals > threshold, 255, 0).astype(np.uint8))
    # Give each scan line enough height for both ZXing and ZBar.
    stack = np.stack(bands)
    # Two disjoint sets of scan lines must agree on a single valid GTIN.
    first = product_digits(np.repeat(stack[:,::2].reshape(-1,w), 3, axis=0))
    if first and first == product_digits(np.repeat(stack[:,1::2].reshape(-1,w), 3, axis=0)):
        return first
    return b''


def product_digits(image):
    from products import valid
    try:
        import zxingcpp as zx
    except ImportError:
        from pyzbar.pyzbar import decode as zbar, ZBarSymbol
        found = zbar(image, symbols=[ZBarSymbol.EAN13, ZBarSymbol.EAN8])
        codes = {item.data for item in found}
    else:
        formats = zx.BarcodeFormat.EAN13 | zx.BarcodeFormat.EAN8
        found = zx.read_barcodes(image, formats=formats, try_rotate=False)
        codes = {item.bytes for item in found}
    if len(codes) == 1:
        code = codes.pop()
        if code.isdigit() and valid(code.decode('ascii')):
            return code
    return b''


def read_frame(gray, attempt, cancel):
    # Try the aiming strip first. Alternate rescues to bound work per preview.
    h, w = gray.shape
    angled = straighten(gray)
    if angled is not None:
        code = decode(angled)
        if code or cancel.is_set():
            return code
    band = gray[3*h//8:5*h//8, w//12:w-w//12]
    if angled is not None or attempt % 2 == 0:
        code = recover_product(angled if angled is not None else gray[h//2-72:h//2+72])
        if code or cancel.is_set():
            return code
    if attempt % 2:
        band = enhance(band)
    code = decode(np.ascontiguousarray(band))
    if code or cancel.is_set():
        return code
    # Fast overview for large labels, full detail for dense or off-center codes.
    step = 2 if attempt % 2 == 0 else 1
    return decode(np.ascontiguousarray(gray[::step, ::step]))


def open_camera(factory, index):
    # Two buffers keep the live stream small. Older camera stacks can fall
    # back to the original RGB configuration if YUV setup is unavailable.
    for size, fmt in [((1536, 864), 'YUV420'), ((640, 480), 'RGB888')]:
        cam = factory(index)
        try:
            options = {'buffer_count': 2} if fmt == 'YUV420' else {}
            cam.configure(cam.create_preview_configuration(
                main={'size': size, 'format': fmt}, **options))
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


def capture(cam, width, height, fmt, worker, cancel, preview):
    pending = None
    deadline = time.monotonic() + 30
    attempt = 0
    while not cancel.is_set() and time.monotonic() < deadline:
        raw = cam.capture_array()
        if cancel.is_set():
            break
        # Skip chroma rows and stride padding. The camera is upside down.
        if fmt == 'YUV420':
            gray = raw[:height, :width]
            step = 6
        else:
            gray = raw[:, :, 1]
            step = 3
        gray = gray[::-1, ::-1]
        preview(np.ascontiguousarray(gray[::step, ::step]))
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
            pending = worker.submit(read_frame, gray, attempt, cancel)
            attempt += 1
        cancel.wait(0.055)
    return None
