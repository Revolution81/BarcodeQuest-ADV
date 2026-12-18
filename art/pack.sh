#!/bin/bash
set -eu
cd "$(dirname "$0")"
for dim in 240 320; do
 if [ "$dim" = 240 ]; then s=76; h=106; else s=99; h=137; fi
 for n in {0..3}; do
  convert Floors.png -crop 834x430+$((n%2*836+1))+$((n/2*470+1)) +repage -filter Lanczos -resize "${dim}x${h}!" -unsharp 0x0.6+0.8+0 -depth 8 floor$dim-$n.png
 done
 convert Keep.png -filter Lanczos -resize "${dim}x${h}!" -unsharp 0x0.6+0.85+0 -depth 8 Keep$dim.png
 for i in {0..7}; do
 x=$((i%4*444)); y=$((i/4*444))
 convert Beasts.png -crop 444x444+$x+$y +repage -fuzz 36% -transparent '#ff00ff' -trim +repage -filter Lanczos -resize ${s}x${s} -unsharp 0x0.7+1.25+0 -channel A -threshold 48% +channel -gravity South -background none -extent ${s}x${s} -depth 8 b$dim-$i.png
 done
done
