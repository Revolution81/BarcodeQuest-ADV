"""Direct screen and keyboard access for the Cardputer Zero.

The home screen starts apps with no terminal attached, so the game draws to the
LCD framebuffer and reads the built-in keypad itself.
Run `python3 zero_io.py` to print what was found.
"""
import fcntl, glob, os, pathlib, struct, sys, time

W, H = 320, 170
KEYPADS = ('/dev/input/by-path/platform-3f804000.i2c-event',)
LOCK = 'M5CardputerZero-APPLaunch_fcntl.lock'


def find_screen(proc='/proc/fb'):
    """Same search order as the stock launcher."""
    for name in ('APPLAUNCH_LINUX_FBDEV_DEVICE', 'LV_LINUX_FBDEV_DEVICE'):
        if os.environ.get(name) and os.path.exists(os.environ[name]):
            return os.environ[name]
    if os.path.exists('/dev/fb_lcd'):
        return '/dev/fb_lcd'
    try:
        for line in pathlib.Path(proc).read_text().splitlines():
            if 'st7789' in line.lower():
                return '/dev/fb' + line.split()[0]
    except OSError:
        pass
    return '/dev/fb0'


def find_keypad():
    names = [os.environ.get(n) for n in ('APPLAUNCH_LINUX_KEYBOARD_DEVICE', 'LV_LINUX_KEYBOARD_DEVICE')]
    for path in [n for n in names if n] + list(KEYPADS):
        if os.path.exists(path):
            return path
    for name in sorted(glob.glob('/sys/class/input/event*/device/name')):
        if 'tca8418' in pathlib.Path(name).read_text().lower():
            return '/dev/input/' + name.split('/')[4]
    return None


class Screen:
    def __init__(self, path='auto'):
        self.path = find_screen() if path == 'auto' else path
        self.file = open(self.path, 'r+b', buffering=0)
        self.query()
        if (self.w, self.h) != (W, H) or self.bits not in (16, 32):
            raise RuntimeError(f'{self.path} is {self.w}x{self.h} at {self.bits} bits, expected 320x170 at 16 or 32')

    def query(self):
        var, fix = bytearray(160), bytearray(80)
        fcntl.ioctl(self.file, 0x4600, var)
        fcntl.ioctl(self.file, 0x4602, fix)
        v = struct.unpack_from('9I', var)
        self.w, self.h, self.xoff, self.yoff, self.bits, self.red = v[0], v[1], v[4], v[5], v[6], v[8]
        # smem_start is a C long, so line_length moves between 32 and 64 bit
        self.stride = struct.unpack_from('I', fix, 48 if struct.calcsize('l') == 8 else 44)[0]

    def show(self, surface):
        import pygame as pg
        if self.bits == 16:
            data, pitch = surface.get_buffer().raw, surface.get_pitch()
        else:
            data, pitch = pg.image.tobytes(surface, 'BGRA' if self.red == 16 else 'RGBA'), W * 4
        row = W * self.bits // 8
        start = self.yoff * self.stride + self.xoff * self.bits // 8
        if pitch == row == self.stride:
            self.file.seek(start)
            self.file.write(data)
            return
        for y in range(H):
            self.file.seek(start + y * self.stride)
            self.file.write(data[y * pitch:y * pitch + row])

    def close(self):
        self.file.close()


# Linux key codes. The keypad's symbol layer has its own codes (69 is the backtick).
KEYS = {1: 27, 28: 13, 96: 13, 14: 8, 111: 8, 69: 96, 41: 96, 103: 59, 108: 46, 105: 44, 106: 47}
KEYS.update(zip(range(2, 12), b'1234567890'))
KEYS.update(zip(range(16, 26), b'qwertyuiop'))
KEYS.update(zip(range(30, 39), b'asdfghjkl'))
KEYS.update(zip(range(44, 51), b'zxcvbnm'))
del KEYS[41]  # percent sign on this keypad
ARROWS = {33: 59, 45: 46, 44: 44, 46: 47}  # F X Z C = up down left right
FN = 464
EVENT = struct.Struct('llHHi')


class Keypad:
    def __init__(self, path=None):
        self.path = path or find_keypad()
        if not self.path:
            raise RuntimeError('built-in keypad not found')
        self.fd = os.open(self.path, os.O_RDONLY | os.O_NONBLOCK)
        self.fn = False

    def read(self, arrows=False):
        """Return new key presses. arrows=True makes plain F/X/Z/C move, as on the home screen."""
        out = []
        while True:
            try:
                data = os.read(self.fd, EVENT.size * 64)
            except BlockingIOError:
                break
            for *_, kind, code, value in EVENT.iter_unpack(data[:len(data) // EVENT.size * EVENT.size]):
                if kind != 1:
                    continue
                if code == FN:
                    self.fn = value != 0
                elif value == 1 or (value == 2 and code == 14):
                    key = ARROWS.get(code) if arrows or self.fn else None
                    key = key or KEYS.get(code)
                    if key:
                        out.append(key)
            if len(data) < EVENT.size * 64:
                break
        return out

    def close(self):
        os.close(self.fd)


def take_screen(wait=3):
    """Ask the home screen to stop drawing (needed when started over SSH)."""
    folders = [os.environ.get('XDG_RUNTIME_DIR', ''), f'/run/user/{os.geteuid()}', '/tmp']
    folder = next(f for f in folders if f.startswith('/') and os.path.isdir(f) and os.access(f, os.W_OK))
    try:
        fd = os.open(os.path.join(folder, LOCK), os.O_RDWR | os.O_CREAT | os.O_CLOEXEC | os.O_NOFOLLOW, 0o600)
    except OSError as exc:
        print('Screen lock:', exc)
        return None
    end = time.monotonic() + wait
    while True:
        try:
            fcntl.flock(fd, fcntl.LOCK_EX | fcntl.LOCK_NB)
            return fd
        except BlockingIOError:
            if time.monotonic() > end:
                print('Screen lock is busy, drawing anyway')
                os.close(fd)
                return None
            time.sleep(.005)


if __name__ == '__main__':
    good = True
    try:
        s = Screen()
        print(f'  OK      screen {s.path} {s.w}x{s.h} {s.bits}-bit')
    except Exception as exc:
        good = False
        print('  PROBLEM screen:', exc)
    try:
        print('  OK      keypad', Keypad().path)
    except Exception as exc:
        good = False
        print('  PROBLEM keypad:', exc)
    sys.exit(not good)
