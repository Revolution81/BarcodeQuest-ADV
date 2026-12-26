# Barcode Quest • Cardputer ADV with U173

This ESP32-S3 edition uses the M5Stack Unit QRCode U173 (STM32F030). Set the side switch to I2C and connect the unit to the Grove port before starting. The sketch uses Wire, GPIO 2 SDA, GPIO 1 SCL, 100 kHz and factory address 0x21.

## Install

Back up your current firmware and saves. For a normal Arduino upload open BarcodeQuestADV/BarcodeQuestADV.ino with engine.h, combat.h and art240.h, pantry.h foodfx.h, worlds.h and worldfx.h in the same folder. Select Huge APP (3 MB, no OTA) under Partition Scheme. Use the M5Cardputer board, Espressif esp32 3.3.5, M5Cardputer 1.1.1, M5Unified and M5GFX 0.3.1, and M5UnitQRCode 1.0.0.

The compiled images are alternatives. Choose only one.

- ADV-U173-app.bin is the application for a compatible app loader with an app slot of at least 2,243,472 bytes. Check the slot size before installing. M5Launcher compatibility has not been verified. Do not write this image at address 0.
- ADV-U173-merged.bin is for a standalone installation at address 0x0. It replaces the bootloader and partition table and can erase the launcher and saves. With esptool 5, substitute your actual serial port for COM5.

    python -m esptool --chip esp32s3 --port COM5 write-flash 0x0 ADV-U173-merged.bin

## Scan

Press Enter on the title, then Enter at the empty champion prompt to trigger the U173. Aim it at one code. Press Enter again to cancel. The scan times out after 12 seconds. If the scanner fails, check the switch, cable and address, then retry. Press Enter on your champion profile to reach the rival prompt and Enter again to scan the rival. Press C on the title to switch between four greens and full color.

The firmware was compiled with the real libraries. Physical scanning, display, keyboard, sound and save behavior still need device testing.

Hardware reference https://docs.m5stack.com/en/unit/Unit_QRCode

## First battle

Open Scanner-test.png on another screen or print it. Cover one code at a time. Scan 1234 for Loga, a rare Wood wyrm with 136 HP. Then scan 321 for your opponent. Typed digits followed by Enter also work. Leading zeros matter. Both editions use the same generator for identical bytes. Use short text codes of up to 96 bytes without embedded NULs. Trailing CR/LF are removed.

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

M on the title switches worlds. M before entering a rival code cycles the opponent’s world. Try 1007 for coffee or 1001 for a burger. The ADV uses offline generation.
