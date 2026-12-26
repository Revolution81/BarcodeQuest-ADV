#!/bin/bash
set -e
python -m ziglang c++ -target wasm32-freestanding -nostdlib -fno-builtin -fno-exceptions -fno-rtti -O3 -Wl,--no-entry -Wl,--export={render,press,state,scanning,failed,step,randomize,changed,dataSize,dataPtr,pantryPtr,worldPtr,eclipsePtr,theme,rivalTheme,restoreTheme,validate,audioEvent,combatPCM,combatRate,combatSize,palette} core.cpp -o game.wasm
python -c "import base64;open('EclipseKeep.html','w').write(open('shell.html').read().replace('WASMBYTES',base64.b64encode(open('game.wasm','rb').read()).decode()))"
