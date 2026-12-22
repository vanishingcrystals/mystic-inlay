#!/bin/sh
# final room plates, 1616x848
cd "$(dirname "$0")/../../build/art" || exit 1
for r in 1 2 3 4 5; do for b in 0 1; do
 povray +I../../src/povray/room.pov +L. +W1616 +H848 +A0.12 +AM2 +R3 Declare=ROOM=$r Declare=BAD=$b +Oroom_${r}_$b.png -D >/dev/null 2>&1
done; done; echo rooms done
