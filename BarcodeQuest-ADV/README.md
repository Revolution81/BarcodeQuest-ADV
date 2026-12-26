# Barcode Quest • Cardputer ADV with U173

This ESP32-S3 edition uses the M5Stack Unit QRCode U173 (STM32F030). Set the side switch to I2C and connect the unit to the Grove port before starting. The sketch uses Wire, GPIO 2 SDA, GPIO 1 SCL, 100 kHz and factory address 0x21.

## Install

Back up your current firmware and saves. For a normal Arduino upload open BarcodeQuestADV/BarcodeQuestADV.ino with engine.h, combat.h and art240.h, pantry.h and foodfx.h in the same folder. Use the M5Cardputer board, Espressif esp32 3.3.5, M5Cardputer 1.1.1, M5Unified and M5GFX 0.3.1, and M5UnitQRCode 1.0.0.

The compiled images are alternatives. Choose only one.

- ADV-U173-app.bin is the application for a compatible app loader such as M5Launcher. Do not write this image at address 0.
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

## Everyday Mayhem

M on the title switches worlds. M before entering a rival code toggles the opponent’s world. Try 1007 for coffee or 1001 for a burger. The ADV uses offline generation.
