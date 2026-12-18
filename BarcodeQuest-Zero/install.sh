#!/bin/bash
set -eu
cd "$(dirname "$0")"
sudo apt-get update
sudo apt-get install -y g++ python3-pygame python3-numpy python3-picamera2 python3-pyzbar libzbar0
/usr/bin/python3 game.py --test
/usr/bin/python3 - <<'PY'
from picamera2 import Picamera2
from pyzbar.pyzbar import decode
cams=Picamera2.global_camera_info()
if not any('imx219' in str(c).lower() for c in cams):
    raise SystemExit('IMX219 missing. Check camera support on the Zero OS.')
print('IMX219 detected. Start with bash play.sh')
PY
