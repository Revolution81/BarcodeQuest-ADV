#!/bin/bash
# Installs Barcode Quest and adds two home screen icons. Safe to run again.
set -eu
cd "$(dirname "$0")"
here=$PWD
case $here in *[!A-Za-z0-9/._-]*) echo "Move this folder to a path without spaces or symbols."; exit 1;; esac
sudo apt-get update
sudo apt-get install -y --no-install-recommends git g++ python3-pygame python3-numpy
# Camera scanning is optional: a problem here must not stop the game from installing.
sudo apt-get install -y --no-install-recommends python3-picamera2 || echo "Camera support did not install."
decoder() { /usr/bin/python3 -c 'import zxingcpp' 2>/dev/null || /usr/bin/python3 -c 'import pyzbar.pyzbar' 2>/dev/null; }
if ! decoder; then
  # Debian trixie has no python3-pyzbar package, so it comes from pip.
  sudo apt-get install -y --no-install-recommends python3-pip libzbar0 || true
  /usr/bin/python3 -m pip install --user --break-system-packages pyzbar || true
fi
echo "Building the game..."
/usr/bin/python3 game.py --test

root=/usr/share/APPLaunch
if [ -d $root/applications ]; then
  sudo install -m 644 barcodequest_100.png $root/share/images/barcodequest_100.png
  icon() {
    printf '[Desktop Entry]\nName=%s\nExec=%s\nTerminal=%s\nIcon=share/images/barcodequest_100.png\nType=Application\n' "$2" "$3" "$4" |
      sudo tee "$root/applications/$1.desktop" >/dev/null
  }
  icon barcodequest "Barcode Quest" "bash $here/play.sh --fb" false
  if git rev-parse HEAD >/dev/null 2>&1; then icon barcodequest-update "BQ Update" "bash $here/update.sh" true; fi
  echo "Home screen icons added."
else
  echo "Home screen folder not found. Start with: bash play.sh --fb"
fi

echo "Checking the hardware..."
/usr/bin/python3 zero_io.py || true
/usr/bin/python3 - <<'PY'
try:
    from picamera2 import Picamera2
    found=any('imx219' in str(c).lower() for c in Picamera2.global_camera_info())
    print('  OK      camera' if found else '  PROBLEM camera: IMX219 not found (typing digits still works)')
except Exception as exc:
    print('  PROBLEM camera:',exc)
PY
if decoder; then echo "  OK      barcode reader"; else echo "  PROBLEM barcode reader (typing digits still works)"; fi
echo "Done. Open Barcode Quest from the home screen."
