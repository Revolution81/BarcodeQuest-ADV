"""Native IMX219 scanner. Keep a single owner during fast cancel and retry."""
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

def scan(cancel, preview):
    from picamera2 import Picamera2
    with _lock:
        if cancel.is_set():
            return None
        cameras = Picamera2.global_camera_info()
        index = next((i for i,c in enumerate(cameras)
                      if 'imx219' in str(c).lower()), None)
        if index is None:
            raise RuntimeError('Built-in IMX219 not detected')
        cam = Picamera2(index)
        try:
            cam.configure(cam.create_preview_configuration(
                main={'size':(640,480),'format':'RGB888'}))
            cam.start()
            deadline = time.monotonic() + 15
            while not cancel.is_set() and time.monotonic() < deadline:
                # The Zero's camera is mounted upside down: turn it 180 degrees.
                frame = np.ascontiguousarray(cam.capture_array()[::-1, ::-1])
                if cancel.is_set():
                    break
                preview(frame)
                code = decode(frame)
                if code:
                    return code
        finally:
            cam.close()
    return None
