# Barcode Quest · Six Worlds

Scan a barcode to summon a champion. All 48 fighters and 30 stages work offline.

![A battle from each world](Six-Worlds.png)

## Choose a world

Press **W** at the title, then **1–6**. You can also preview with **A/D** and confirm with **Enter**. **M** cycles through the worlds. Choose again at the empty rival prompt to change just the opponent. Try a coffee cup against a T. rex by choosing world 2, entering 1007, confirming your fighter, then choosing world 6 and entering 1007 again.

| Key | World | 1007 | 1001 |
| --- | --- | --- | --- |
| 1 | Eclipse Keep | Knight | Dragon |
| 2 | Everyday Mayhem | Coffee cup | Burger |
| 3 | Farmageddon | Rooster | Tractor |
| 4 | Ocean Oddities | Shark | Crab |
| 5 | Cyber City | Robot | Toaster |
| 6 | Jurassic Chaos | T. rex | Triceratops |

Each world has eight fighters, five stages and a separate roster of 24 champions. Press **R** at the title to see the current roster or **T** at the empty rival prompt to start a solo run.

## Everyday Mayhem

Try a boxing coffee mug against a cheeseburger. On the empty rival screen, press **M** to change only your opponent’s world. Use **321** in Eclipse Keep to fight a dragon. Press **T** for the five-stop solo run through the diner, orchard, store, sunset market and county fair.

| Offline code | Fighter | Special |
| --- | --- | --- |
| 1007 | Coffee cup | Espresso Blast |
| 1001 | Cheeseburger | Patty Slam |
| 1005 | Chips | Salt Storm |
| 1003 | Soda | Fizz Cannon |
| 1002 | Milk | Calcium Cannon |
| 1000 | Toilet roll | Unravel |
| 1015 | Hot sauce | Scoville Strike |
| 1011 | Banana | Slipstream |

Codes generate the same stats in all six worlds. The Zero can optionally use [Open Food Facts](https://world.openfoodfacts.org/) to match real grocery categories. Press **O**, then **Y** on the Mayhem title to send eligible numeric product codes for this session. Matches change a fighter’s form and sound without changing stats. See the [Zero guide](BarcodeQuest-Zero/README.md) for privacy and caching details.

## The Eclipse Keep

![Title screen and five tower battles](EclipseKeep.png)

## Choose your device

| Device | Scanner | Download | Setup |
| --- | --- | --- | --- |
| Cardputer ADV · 240×135 | M5Stack U173 over Grove I²C | [ADV firmware and source](https://github.com/Revolution81/Cardputer-BarcodeQuest/raw/refs/heads/zero-dev/downloads/BarcodeQuest-ADV-U173.zip) | [ADV instructions](BarcodeQuest-ADV/README.md) |
| Cardputer Zero · 320×170 | Built-in IMX219 camera | [Zero game and installer](https://github.com/Revolution81/Cardputer-BarcodeQuest/raw/refs/heads/zero-dev/downloads/BarcodeQuest-Zero-Camera.zip) | [Zero instructions](BarcodeQuest-Zero/README.md) |

**ADV owners** — Use [ADV-U173-app.bin](BarcodeQuest-ADV/ADV-U173-app.bin) only with a compatible loader and a slot of at least 2,243,472 bytes. This build uses Huge APP (3 MB). The merged image is for standalone installation and can overwrite your launcher and saves. Back up first.

**Zero owners** — Follow the [Zero instructions](BarcodeQuest-Zero/README.md) to install with git. That adds home screen icons for playing and updating. The Lite model lacks the built-in camera.

**Desktop** — [Download the standalone game](https://github.com/Revolution81/Cardputer-BarcodeQuest/raw/refs/heads/zero-dev/web/EclipseKeep.html) and open it locally. Use typed digits or a keyboard-style scanner. This edition runs offline.

## Combat sounds

Each creature has a distinct attack. Specials add fire, water, wood or lightning. Critical hits and shield blocks have separate impact sounds. All samples play offline. The Zero needs no additional packages for sound.

[Listen to the eight attacks and four specials](Attacks.wav) · Knight, Dragon, Slime, Ghost, Lion, Wyrm, Maw, Raven, then Fire, Water, Wood and Volt.

## First battle

Open the [test sheet](BarcodeQuest-ADV/Scanner-test.png) on a second screen. Cover one code at a time. Press Enter at the title, then Enter at the empty prompt to scan. In Eclipse Keep, try 1234 for Loga, a rare Wood wyrm. Confirm the profile and scan 321 for a Fire dragon. Typed digits also work. Leading zeroes matter.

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

- Run `python3 art/worlds.py` with ImageMagick to generate worlds.h for the four newest worlds. Keep worldfx.h identical on both devices. Run `python3 art/pantry.py` with ImageMagick to regenerate each indexed pantry.h. Keep foodfx.h identical on both handhelds. All six rosters retain the original Save layout. Rebuild the ADV binaries and its ZIP before running `bash tests/package.sh`.
- Source illustrations, resized sprites and background images are in [art](art). Run `bash art/pack.sh` and `python3 art/compile.py` with ImageMagick to regenerate both RGB565 headers.
- For the browser build, install the Python package ziglang 0.13.0 and run `cd web && bash wasm.sh`.
- Run `bash tests/check.sh` from the root with g++, Python 3, pygame, NumPy, qrcode, Pillow and zxing-cpp. This exercises both screen sizes, simulated battles, code handling and the Zero decoder with simulated camera frames.

The ADV firmware compiled with the ESP32 toolchain. This six-world update still needs physical testing on both handhelds.

Working on this project? Start with [HANDOFF.md](HANDOFF.md).
