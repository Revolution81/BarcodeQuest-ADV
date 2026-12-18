# Barcode Quest • Cardputer Zero with built-in camera

For the standard Linux Cardputer Zero with the IMX219 sensor. No U173, Grove connection or external webcam is needed. The Lite model lacks this camera.

Copy the extracted BarcodeQuest-Zero folder to a writable location on the Zero. In the device terminal, enter that folder and run the following commands.

    bash install.sh
    bash play.sh

The installer uses apt on Raspberry Pi OS-style systems, builds the local game engine with g++, tests the renderer and checks for the IMX219. Package availability on the stock Zero OS remains unverified. If dependencies are already installed, bash play.sh works directly. The dependencies are Python 3, pygame, NumPy, Picamera2 and either pyzbar with libzbar or zxing-cpp. No ESP32 firmware flashing is involved.

## Scan

Press Enter on the title, then Enter on the empty champion prompt. Center one code in the live viewfinder. Allow good light and enough distance to see the white border. Enter cancels. Scanning times out after 15 seconds. Enter on the profile opens the rival prompt. Press Enter again to scan your opponent.

If no preview opens, check the terminal message and run /usr/bin/python3 -c "from picamera2 import Picamera2; print(Picamera2.global_camera_info())" to check for IMX219. Close other camera apps.

The default is a 320×170 color SDL window. Try bash play.sh --fullscreen or bash play.sh --dmg. If needed, bash play.sh --fb /dev/fb0 supports an available 320×170 RGB565 or 32-bit framebuffer with standard channel order and zero offset. Esc on the title exits. Progress is saved in ~/.barcode_quest_eclipse.json.

The renderer and QR image decoding were tested on a host computer with simulated camera input. The physical sensor, display, audio, keyboard and stock OS integration remain unverified.

Hardware reference https://docs.m5stack.com/en/CardputerZero

## First battle

Open Scanner-test.png on another screen or print it. Cover one code at a time. Scan 1234 for Loga, a rare Wood wyrm with 136 HP. Then scan 321 for your opponent. Typed digits followed by Enter also work. Leading zeros matter. Both editions use the same generator for identical bytes. Use short text codes of up to 96 bytes without embedded NULs. Trailing CR/LF are removed.

A attacks. D guards first and halves incoming damage. Each adds one gem. S spends three gems for a special. T at the empty rival prompt starts the five-floor tower. X rolls a random fighter. R at the title recalls your 24 most recent champions. H opens the guide. Esc or backtick goes back.
