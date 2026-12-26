# Barcode Quest · The Eclipse Keep

Scan a code to summon a champion, then scan another to challenge a rival. The same code generates the same fighter on both handhelds. Collect eight creature types and climb five floors to earn a crown.

![Title screen and five tower battles](EclipseKeep.png)

## Choose your device

| Device | Scanner | Download | Setup |
| --- | --- | --- | --- |
| Cardputer ADV · 240×135 | M5Stack U173 over Grove I²C | [ADV firmware and source](https://github.com/Revolution81/Cardputer-BarcodeQuest/raw/refs/heads/main/downloads/BarcodeQuest-ADV-U173.zip) | [ADV instructions](BarcodeQuest-ADV/README.md) |
| Cardputer Zero · 320×170 | Built-in IMX219 camera | [Zero game and installer](https://github.com/Revolution81/Cardputer-BarcodeQuest/raw/refs/heads/main/downloads/BarcodeQuest-Zero-Camera.zip) | [Zero instructions](BarcodeQuest-Zero/README.md) |

**ADV owners** — Use [ADV-U173-app.bin](BarcodeQuest-ADV/ADV-U173-app.bin) with a compatible app loader. The merged image is for standalone installation and can overwrite your launcher and saves. Back up first.

**Zero owners** — Follow the [Zero instructions](BarcodeQuest-Zero/README.md) to install with git. That adds home screen icons for playing and updating. The Lite model lacks the built-in camera.

**Desktop** — [Download the standalone game](https://github.com/Revolution81/Cardputer-BarcodeQuest/raw/refs/heads/main/web/EclipseKeep.html) and open it locally. Use typed digits or a keyboard-style scanner. This edition runs offline.

## Combat sounds

Each creature has a distinct attack. Specials add fire, water, wood or lightning. Critical hits and shield blocks have separate impact sounds. All samples play offline. The Zero needs no additional packages for sound.

[Listen to the eight attacks and four specials](Attacks.wav) · Knight, Dragon, Slime, Ghost, Lion, Wyrm, Maw, Raven, then Fire, Water, Wood and Volt.

## First battle

Open the [test sheet](BarcodeQuest-ADV/Scanner-test.png) on a second screen. Cover one code at a time. Press Enter at the title, then Enter at the empty prompt to scan. Try 1234 for Loga, a rare Wood wyrm. Confirm the profile and scan 321 for a Fire dragon. Typed digits also work. Leading zeroes matter.

| Key | Action |
| --- | --- |
| A / D | Attack or guard. Both earn one gem. Guard goes first and halves damage. |
| S | Spend three gems on a double-strength special. |
| T | Start the tower at the empty rival prompt. |
| X | Random fighter at an empty scan prompt. |
| 2 | At the title, start a two-player duel: A/S/D against J/K/L, best of three. |
| R / H / C | At the title, open the roster, view the guide or switch palettes. |
| Esc or backtick | Go back. Leaving a fight ends the run. |

Fire beats Wood, Wood beats Volt, Volt beats Water, and Water beats Fire. Your last 24 champions are saved locally.

## Development

The handheld folders are self-contained. Keep both copies of engine.h in sync. The browser uses the ADV engine. See the device guides for dependencies and build settings. [Checksums](SHA256SUMS) cover the downloadable packages, firmware and browser game.

- Source illustrations, resized sprites and background images are in [art](art). Run `bash art/pack.sh` and `python3 art/compile.py` with ImageMagick to regenerate both RGB565 headers.
- For the browser build, install the Python package ziglang 0.13.0 and run `cd web && bash wasm.sh`.
- Run `bash tests/check.sh` from the root with g++, Python 3, pygame, NumPy, qrcode, Pillow and zxing-cpp. This exercises both screen sizes, simulated battles, code handling and the Zero decoder with simulated camera frames.

The ADV firmware compiled with the ESP32 toolchain. The Zero version runs on a real Cardputer Zero. The ADV version and its scanner still need device testing.

Working on this project? Start with [HANDOFF.md](HANDOFF.md).
