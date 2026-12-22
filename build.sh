#!/bin/sh
# Builds the game. ./build.sh linux  -> game/mystic (for testing)    ./build.sh windows -> game/MysticInlay.exe
set -e; cd "$(dirname "$0")"; T=${1:-windows}; S=symbian; O=build/$T; mkdir -p $O
# CBase promises zero-filled objects. GCC may delete that fill as dead (it runs before the constructor) unless told not to.
CXXF="-std=gnu++98 -fno-rtti -fno-lifetime-dse -O2 -Wall -Wextra -I$S/inc -I$S/e32"
if [ "$T" = linux ]; then CC=gcc; CXX=g++; FC=gfortran; RT=x86_64-unknown-linux-gnu; CXXF="$CXXF -fno-pic -fno-pie -I/usr/include/SDL2"
else P=x86_64-w64-mingw32; SDL=${SDL2_DIR:-$HOME/tools/SDL2-2.30.10}/$P; CC=$P-gcc; CXX=$P-g++; FC=$P-gfortran; RT=x86_64-pc-windows-gnu; CXXF="$CXXF -I$SDL/include/SDL2"; fi
$CC -O2 -c src/c/lattice.c -o $O/lattice.o; $CC -O2 -w -c src/c/mixer.c -o $O/mixer.o; $CC -O2 -w -c src/c/image.c -o $O/image.o
$FC -O2 -std=f2008 -c src/fortran/membrane.f90 -J $O -o $O/membrane.o
rustc -O -C panic=abort --target $RT src/rust/procgen.rs -o $O/libprocgen.a
for f in e32/e32shim src/inlaygc src/inlayenv src/inlayboard src/inlaywell src/inlayscreens src/inlayapp; do $CXX $CXXF -c $S/$f.cpp -o $O/$(basename $f).o & done; wait
# As on the phone: application code may not own writable static data. Only the e32 layer is exempt.
for f in inlaygc inlayenv inlayboard inlaywell inlayscreens inlayapp; do
  if nm $O/$f.o | grep -E " [bBdD] " | grep -vE "\.(bss|data)|_ZGV|\.refptr|rdata"; then echo "WSD found in $f"; exit 1; fi; done
rm -f $O/dirtyheap.o; W=""; X=""; if [ -n "$DIRTY" ]; then $CC -O2 -c src/c/dirtyheap.c -o $O/dirtyheap.o; W="-Wl,--wrap=malloc,--wrap=realloc"; X=-dirty; fi
if [ "$T" = linux ]; then g++ -no-pie $W $O/*.o $O/libprocgen.a -lSDL2 -lGL -lgfortran -lpthread -ldl -lm -o game/mystic$X
else ICON=$O/icon.res; (cd res && $P-windres icon.rc -O coff -o ../$ICON); $CXX -mwindows $W $O/*.o $ICON $O/libprocgen.a -L$SDL/lib -lmingw32 -lSDL2main -lSDL2 -static -lopengl32 -lole32 -loleaut32 -limm32 -lwinmm -lversion -lsetupapi -lcfgmgr32 -lgdi32 -luserenv -lws2_32 -lntdll -lbcrypt -s -o game/MysticInlay$X.exe; fi
echo built $T
