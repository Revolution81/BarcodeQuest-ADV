# Barcode Quest • Cardputer Zero with built-in camera

For the standard Linux Cardputer Zero with the IMX219 sensor. No U173, Grove connection or external webcam is needed. The Lite model lacks this camera.

## If an update stops

Check the last line in BQ Update. During download the updater shows Git progress. After that, packing and compiling work offline. The Zero packs the graphics and samples separately to keep compiler memory low. The previous shared library stays in place until compilation completes. New updater runs log to `~/bq-update.log`. The first update from an older version still uses the old updater and its `/tmp/bq-test.log` for that run.

If the network drops before the download completes, you can try the new game offline with an existing installation. Download [the Zero ZIP](https://github.com/Revolution81/Cardputer-BarcodeQuest/raw/refs/heads/zero-dev/downloads/BarcodeQuest-Zero-Camera.zip) on another device and copy it to your Zero home folder. Run these commands in the Zero terminal. They leave the installed folder and icons alone and use the same saved rosters.

    trial=$(mktemp -d)
    python3 -m zipfile -e ~/BarcodeQuest-Zero-Camera.zip "$trial" && bash "$trial/BarcodeQuest-Zero/play.sh" --fb

## Install

In the Zero's terminal or over SSH, on Wi-Fi:

    sudo apt-get update && sudo apt-get install -y git
    git clone --depth 1 -b zero-dev https://github.com/Revolution81/Cardputer-BarcodeQuest ~/bq
    bash ~/bq/BarcodeQuest-Zero/install.sh

This installs the dependencies, builds the engine with g++, prints a screen, keypad and camera check, and adds two home screen icons:

- **Barcode Quest** plays the game. Esc on the title exits. Holding Esc for three seconds closes it from anywhere.
- **BQ Update** pulls the newest commit of the installed branch, builds and tests it, and returns to the previous version if that fails.

Keep the folder where it is, because the icons point to it. If the game closes straight away, open BQ Update: it shows the last error, which is saved in ~/barcodequest.log.

The zip download also works with install.sh, but without git it has no BQ Update icon. Package availability on the stock Zero OS remains unverified.

## Scan

Hold product barcodes about 12 inches (30 cm) from the camera so the bars fit between the marks, and keep still. The picture is zoomed, and the lens is blurry up close, so moving nearer makes scanning worse. If a scan gives up, the last view is saved in ~/barcodequest-scan.png on the device only.


Press Enter on the title, then Enter on the empty champion prompt. Center one code in the gold brackets. Keep the bars upright with clear space on both ends. Start far enough back that the bars look sharp, then move closer slowly. If the label is glossy, tilt it slightly to move glare off the lines. For QR codes, keep the entire square and its white border visible. Enter cancels. Scanning times out after 30 seconds.

The Zero tries 1536×864 grayscale scanning with a 256×144 viewfinder. It estimates the tilt of the bars and samples across them. It checks the center strip first, then alternates between a quick overview and a full-resolution pass with extra edge contrast in the strip. Only one frame is decoded at a time while the preview continues. If high-resolution setup fails, it retries the original 640×480 camera mode. Enter on the profile opens the rival prompt. Press Enter again to scan your opponent.

For product labels, keep the center of the bars between the brackets with blank space on both sides. Try moving back slowly if the thin lines blend together. On round bottles turn the label toward the lens and avoid reflected light. The hints rotate on a timer. They do not measure focus.

The extra UPC-A and EAN recovery pass tries several blur widths on seven strips and adjusts for uneven lighting. Two groups of strips must agree on a number with a valid check digit. This runs locally with the existing decoder and NumPy. The ordinary QR and barcode paths remain available.

If no preview opens, check the terminal message and run /usr/bin/python3 -c "from picamera2 import Picamera2; print(Picamera2.global_camera_info())" to check for IMX219. Close other camera apps.

bash play.sh --fb draws straight on the built-in LCD, which is what the icon uses. It also works over SSH and pauses the home screen while it runs. Without --fb it opens a 320×170 SDL window. Add --dmg for green. Progress is saved in ~/.barcode_quest_eclipse.json.

The renderer and QR image decoding were tested on a host computer with a simulated camera, LCD and keypad. The physical sensor, display, audio, keyboard and stock OS integration remain unverified.

Hardware reference https://docs.m5stack.com/en/CardputerZero

## First battle

Open Scanner-test.png on another screen or print it. Cover one code at a time. Scan 1234 for Loga, a rare Wood wyrm with 136 HP. Then scan 321 for your opponent. Typed digits followed by Enter also work. Leading zeros matter. Both editions use the same generator for identical bytes. Any text QR code works, however long, as long as the camera can read it. Trailing CR/LF are removed.

In fights and the roster, Z and C move left and right, as on the home screen.

A attacks. D guards first and halves incoming damage. Each adds one gem. S spends three gems for a special. T at the empty rival prompt starts the five-floor tower. X rolls a random fighter. R at the title recalls your 24 most recent champions. H opens the guide. Esc or backtick goes back.

### Two players

Press 2 on the title. Player 1 summons, presses Enter and passes the Cardputer over for player 2 to summon. Then share the keyboard: player 1 uses A, S and D for hit, special and guard, and player 2 uses J, K and L. Picks stay hidden behind READY! until both are in. Best of three rounds. R starts a rematch and the screen keeps count of duels won. Duels do not change your solo wins.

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

Press M on the title to switch between separate rosters. Try 1007 for coffee or 1001 for a burger. Press M before entering the rival code to mix worlds. T still starts a five-stop run in your champion’s world.

Optional product matching is off by default. Press O on the Mayhem title, then Y to enable it until exit. O again stops new requests. Only checksum-valid numeric GTINs (8, 12, 13 or 14 digits) for Mayhem fighters are eligible. Never scan sensitive codes. Open Food Facts receives the product number and the usual connection information. Other QR contents stay local. Matches change appearance, names and sounds only. The last 128 matches are cached by seed. Late matches appear on the next encounter. No connection or no supported category means the ordinary offline fighter stays in play.

Product data from [Open Food Facts](https://world.openfoodfacts.org/) under [ODbL](https://opendatacommons.org/licenses/odbl/1-0/). Coverage varies. This is a food database, so a toilet roll is an offline character.
