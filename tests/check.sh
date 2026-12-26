#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cmp BarcodeQuest-ADV/BarcodeQuestADV/engine.h BarcodeQuest-Zero/engine/engine.h
cmp BarcodeQuest-ADV/BarcodeQuestADV/combat.h BarcodeQuest-Zero/engine/combat.h
cmp BarcodeQuest-ADV/BarcodeQuestADV/foodfx.h BarcodeQuest-Zero/engine/foodfx.h
cmp BarcodeQuest-ADV/BarcodeQuestADV/worldfx.h BarcodeQuest-Zero/engine/worldfx.h
for target in adv zero; do
  flags=(-IBarcodeQuest-ADV/BarcodeQuestADV)
  if [ "$target" = zero ]; then flags=(-DZERO -IBarcodeQuest-Zero/engine); fi
  for suite in tests compare duel combat themes worlds; do
    g++ -std=c++17 -O2 "${flags[@]}" tests/$suite.cpp -o "$work/test"
    (cd "$work" && ./test)
  done
done
python3 BarcodeQuest-Zero/game.py --test
python3 tests/qrtest.py
python3 tests/linear.py
python3 tests/zerotest.py
sha256sum -c SHA256SUMS
python3 tests/foodtest.py
