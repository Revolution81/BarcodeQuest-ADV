# Handoff

Shared notes for whoever works on this next: Claude, ChatGPT or a person.
**Read this first. Update it in the same commit as your change.** Keep it short and current: edit lines instead of adding a diary, since git history already has one.

_Last updated: 2026-12-26 by Claude_

## Rules for working here

1. **Work on the `zero-dev` branch.** The user's Cardputer Zero installs from it. `main` is the copy known to work on the real device (last updated 2026-12-26 to the version that first scanned a product). Bring it up to date with `zero-dev` only when the user agrees.
2. Pull before you start. Do not force-push or rewrite history: the Zero updates with a fast-forward pull.
3. `engine.h` exists twice, in `BarcodeQuest-ADV/BarcodeQuestADV/` and `BarcodeQuest-Zero/engine/`. **The copies must stay identical.**
4. Run `bash tests/package.sh` before pushing. It rebuilds the downloads and checksums and runs every test. Push only if it passes.
5. No file access? Give the user complete files, not fragments, and name the commit you started from.

## What this is

A barcode monster battler for two handhelds. The same code makes the same fighter on both.

| Version | Status |
|---|---|
| **Cardputer Zero** (Linux, 320×170, camera) | Works on the user's real device: install, home screen icon, camera, scanning, play, BQ Update |
| **Cardputer ADV** (ESP32-S3, 240×135, U173 scanner) | Source is current but never run on hardware. The scanner has not arrived. |

Prioritize the Zero and keep updates installable directly from the device.

**Update loop:** push to `zero-dev`, then the user opens **BQ Update** on the Zero. It pulls, runs `game.py --test`, and returns to the old version if that fails.

## Working features

- Both engines use identical combat.h banks, 12 kHz signed mono PCM. Run tests/package.sh after changes. Rebuild the ADV firmware separately first.

- 8 creatures × 4 elements × normal or rare, 5-floor tower, 24-champion roster, saves, color and green palettes.
- Two-player duel (2 on the title): ASD against JKL, hidden picks, best of three. Not yet tried by two people on hardware.
- Barcodes and QR codes from the Zero camera, with no practical length limit.

## Known gaps

- `BarcodeQuest-ADV/*.bin` and the ADV zip were rebuilt with duels and combat audio. Physical audio remains unverified.
- The ADV sketch still limits scanned codes to about 96 bytes.
- Not confirmed on the Zero: sound, very dense QR codes, updating over the phone hotspot.

## Decisions to keep

- Stats come only from the code itself, offline. Anything looked up online must not change them, or duels stop being fair and roster entries change.
- Do not change `hash()` or the order of rolls in `summon()`: every saved creature would become a different one.
- Changing the `Save` struct needs a new `version` and a way to carry over old saves. `validate()` currently wipes any other version, and `game.py` ignores saves of a different size.
- Creature type determines appearance and attack sound. Element and stats decide fights.
- Detailed gothic pixel art. The user rejected a "Pokémon-looking" design. Original characters only: no real brands, logos or other games' characters.

## Zero facts learned the hard way

- Home screen apps start with no terminal. Read keys from the keypad device and draw to the framebuffer (`zero_io.py`).
- Do not use `/sys/class/graphics/<name>` to size the screen: the launcher may pass `/dev/fb_lcd`. Use ioctl.
- F/X/Z/C are the arrow keys. Backtick is key code 69. Holding Esc for 3 seconds sends SIGTERM.
- The camera is mounted upside down, so `scanner.py` turns frames 180 degrees.
- **Product barcode scanning works on the device since `a4ec1cc`** (first confirmed 2026-12-26 with a PEZ pack). It failed with the 640x480 and 1536x864 versions. Likely cause (not proven with a real photo): the lens has a fixed focus and is very soft up close, and the old viewfinder made people hold the code about 3 inches away.
  - Ordinary readers, sharpening and Wiener deblurring all stop at a blur about 2 thin bars wide. Do not spend more time on those.
  - `blurry.h` guesses digits, blurs them like the lens, and compares. In simulation it reads blur over 4 bars wide. It handles EAN-13, UPC-A and UPC-E (small soda cans), not EAN-8.
  - Keep: 1920x1080 (unscaled detail), the zoomed viewfinder (a code spans the marks at about 12 inches, the distance that worked for the user), and needing two strips or frames to agree.
  - ZBar must return UPC-A as 13 digits. Adding UPCA or UPCE to its symbol list changes the text, and so the fighter.
  - A failed scan saves the view to `~/barcodequest-scan.png`. **Ask the user for that photo before guessing again.**
- The system is Debian trixie, which has no `python3-pyzbar` package. `install.sh` uses pip. Optional packages must never stop the install.
- New dependencies: BQ Update does not install packages, so the user would have to run `install.sh` again. Avoid them.
- Errors from the last run are in `~/barcodequest.log`, and BQ Update shows them.

## Art pipeline

Sources are `art/Beasts.png` (4×2 creatures on #FF00FF, facing right), `Keep.png` and `Floors.png`. With ImageMagick, run `bash art/pack.sh`, then `python3 art/compile.py`. Avoid pink, magenta and purple in creatures because the background removal eats them.

## Next

1. **Food monsters** (the user's idea, inspired by the snack-comes-alive look in Warcodes; planned, not started):
   - Look up the product with Open Food Facts on the Zero. No login, 15 reads a minute, custom User-Agent required.
   - Pick one of 8 forms by category: chip golem, soda elemental, candy beast, cereal knight, noodle hydra, fruit and vegetable brute, ice cream yeti, cardboard box mimic for everything else.
   - Tint it with the package's main colors from the camera.
   - Offline, use today's creature and let it awaken later. Looks only, stats unchanged.
   - Needs a new 4×2 sprite sheet from the user, in the same style and size as `Beasts.png`.
2. Ideas not agreed yet: loot from food types, element colors and a rare glow, a fair fight option for duels, music.
