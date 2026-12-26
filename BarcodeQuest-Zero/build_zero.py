"""Build on low-memory Linux boards without millions of C++ integer literals."""
import array
import fcntl
from pathlib import Path
import re
import shutil
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parent
TYPES = {'unsigned short': 'H', 'uint16_t': 'H', 'uint8_t': 'B', 'int8_t': 'b'}


def pack(source, dest):
    # The game headers contain decimal arrays only. Feed the native bytes to
    # GNU as and leave just the corresponding declarations for the C++ compiler.
    with source.open() as src, dest.open('w') as out:
        for line in src:
            if not line.strip() or line.startswith('//'):
                continue
            match = re.fullmatch(r'static const (.+?) (\w+)\[(\d*)\](?:\[(\d+)\])?=\{', line.strip())
            if not match:
                raise ValueError(f'Unexpected array in {source.name}')
            dtype, name, rows, width = match.groups()
            values = array.array(TYPES[dtype])
            for line in src:
                data, end, tail = line.partition('};')
                numbers = data.replace('{', '').replace('}', '').strip(' ,\n')
                if numbers:
                    values.extend(map(int, numbers.split(',')))
                if end:
                    if tail.strip():
                        raise ValueError(name)
                    break
            else:
                raise ValueError(f'Incomplete array {name}')
            count = int(rows) if rows else len(values) // int(width or 1)
            if not count or count * int(width or 1) != len(values):
                raise ValueError(f'Incorrect length for {name}')
            with (dest.parent.parent / (name + '.bin')).open('wb') as buf:
                values.tofile(buf)
            shape = f'[{count}]' + (f'[{width}]' if width else '')
            print(f'extern "C" const {dtype} {name}{shape};', file=out)
            print(f'asm(R"(.pushsection .rodata\n.balign 4\n.global {name}\n.hidden {name}\n{name}:\n.incbin "{name}.bin"\n.popsection\n)");', file=out)


def build():
    lib = ROOT / 'zero.so'
    sources = [ROOT / 'core.cpp', ROOT / 'blurry.h', Path(__file__), *sorted((ROOT / 'engine').glob('*.h'))]
    with (ROOT / 'core.cpp').open() as lock:
        fcntl.flock(lock, fcntl.LOCK_EX)
        if lib.exists() and lib.stat().st_mtime_ns >= max(p.stat().st_mtime_ns for p in sources):
            return lib
        with tempfile.TemporaryDirectory(dir=ROOT) as tmp:
            work = Path(tmp)
            (work / 'engine').mkdir()
            for path in sources:
                if path.suffix == '.py':
                    continue
                dest = work / path.relative_to(ROOT)
                if path.name in ('core.cpp', 'engine.h', 'blurry.h'):
                    shutil.copyfile(path, dest)
                else:
                    print('Packing', path.name, flush=True)
                    pack(path, dest)
            print('Compiling game logic...', flush=True)
            subprocess.run(['g++', '-std=c++17', '-O2', '-shared', '-fPIC', '-DZERO',
                            'core.cpp', '-o', 'zero.so'], cwd=work, check=True)
            (work / 'zero.so').replace(lib)
    return lib


if __name__ == '__main__':
    build()
