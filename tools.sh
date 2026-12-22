#!/bin/sh
# Compiles the instruments and players used by src/python/conduct.py and sfx.py into build/
set -e; cd "$(dirname "$0")"; mkdir -p build/score build/wav build/sfx build/art build/gimp game/data/music ost
g++ -std=gnu++98 -fno-lifetime-dse -O2 -Isymbian/e32 -I/usr/include/SDL2 -o build/inlaysynth symbian/synth/inlaysynth.cpp symbian/e32/e32shim.cpp -lSDL2
gfortran -O2 -std=f2008 -ffree-line-length-none src/fortran/strings.f90 -o build/strings
rustc -O src/rust/cloud.rs -o build/cloud
rustc -O src/rust/master.rs -o build/master
"${FBC:-fbc}" -lang fb -O 2 src/freebasic/chip.bas -x build/chip
echo tools built
