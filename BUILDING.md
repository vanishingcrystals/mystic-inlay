# Building Mystic Inlay

The game is cross-compiled from Linux to Windows. Everything it needs at run time is already in `game/data`, so step 1 is enough to get a playable build.

## 1. The game

```sh
./build.sh windows    # game/MysticInlay.exe
./build.sh linux      # game/mystic, for testing
```

Needs mingw-w64 with g++ and gfortran, `rustc` with the `x86_64-pc-windows-gnu` target, and the SDL2 mingw development package. Set `SDL2_DIR` to the SDL2 folder that contains `x86_64-w64-mingw32`.

The Linux build has a test harness that plays by itself:

```sh
game/mystic --test 10 100 3600 99999 out    # the commission, from panel 1
game/mystic --test 11 100 3600 99999 out    # the long gallery
```

`DIRTY=1 ./build.sh windows` makes a build in which every allocation is pre-filled with rubbish. Run it before a release: Wine and fresh Linux processes tend to hand out zeroed memory, which hides uninitialised members that real Windows will not.

## 2. Regenerating the content (optional)

Run from the repository root unless noted.

```sh
./tools.sh                                                   # FBC=/path/to/fbc if FreeBASIC is not on PATH
(cd src/lisp && for f in shapes panels score; do sbcl --script $f.lisp; done)
for p in Balance Voicing; do (cd src/fsharp/$p && dotnet build -c Release && dotnet bin/Release/net8.0/$p.dll); done
src/faust/render.sh "$PWD/build/sfx/sfx_00.wav"; build/chip sfx build/sfx
(cd src/python && python3 conduct.py play && python3 conduct.py mix && python3 conduct.py ost && python3 sfx.py)
```

Audio also needs Csound 6, ChucK, Faust, SoX, Julia (`JULIA=/path/to/julia`), flac, the Dragonfly Hall VST3 and the Python packages numpy, soundfile and pedalboard.
The whispers in `assets/voice` and the letters in `game/data/voice` are supplied ready-made.

Art: `src/julia/wallpaper.jl` and `plaster.jl`, then `src/povray/render_all.sh`, `src/blender/props.py`, `src/blender/previous.py` and `src/gimp/grade.scm`, and finally `src/python/pack.py`, which writes the atlas, the fonts and `symbian/inc/atlasdata.h`.

## Who does what

| Language | Where | Job |
|---|---|---|
| C++ (Symbian style) | `symbian/` | The game. `e32/` is a small stand-in for the Symbian base classes: T/C/R/M classes, two-phase construction, cleanup stack, leaves and TRAP, descriptors, active objects. No STL, no exceptions in application code, no writable static data. |
| C | `src/c` | Lattice geometry, streaming mixer |
| Rust | `src/rust` | Panel generator, the Architect, granular whispers, true-peak mastering |
| Fortran | `src/fortran` | The membrane that ripples the room, the Well's rims, plucked strings, music box |
| Common Lisp | `src/lisp` | Panels, story and score |
| F# | `src/fsharp` | Simulated playtester that tunes the belt, voice-leading of the pads |
| Julia | `src/julia` | Wallpaper, plaster, PADsynth pads |
| FreeBASIC | `src/freebasic` | Chip arpeggios, sound effects |
| Csound, ChucK, Faust | `src/csound`, `src/chuck`, `src/faust` | Choir, viol and scream; glass harmonica; the in-time bell |
| Python | `src/python` | Conductor and mixer, atlas and font packing |
| Blender, POV-Ray, GIMP | `src/blender`, `src/povray`, `src/gimp` | Props, wardens and title; rooms, console and matcaps; grading |
