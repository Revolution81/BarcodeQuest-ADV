#!/bin/bash
# Rebuild the Zero download, browser game (if ziglang is installed) and checksums, then run every test.
set -eu
cd "$(dirname "$0")/.."
cmp BarcodeQuest-ADV/BarcodeQuestADV/engine.h BarcodeQuest-Zero/engine/engine.h
if python3 -c 'import ziglang' 2>/dev/null; then
  bin=$(mktemp -d); ln -s "$(command -v python3)" "$bin/python"
  (cd web && PATH=$bin:$PATH bash wasm.sh); rm -r "$bin"
else echo "ziglang not installed: web/EclipseKeep.html was NOT rebuilt"; fi
rm -rf BarcodeQuest-Zero/__pycache__ downloads/BarcodeQuest-Zero-Camera.zip
zip -qr -X downloads/BarcodeQuest-Zero-Camera.zip BarcodeQuest-Zero -x '*.so' '*/__pycache__/*'
for f in downloads/BarcodeQuest-Zero-Camera.zip web/EclipseKeep.html; do
  h=$(sha256sum "$f" | cut -c1-64); sed -i "s#^[0-9a-f]*  $f#$h  $f#" SHA256SUMS
done
bash tests/check.sh
