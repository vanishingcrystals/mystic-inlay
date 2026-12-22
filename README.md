# Mystic Inlay

A psychological-horror stone-setting puzzle game for Windows, in the tradition of *Puzzle Inlay* and *Magic Inlay*, with a well in the floor that owes a good deal to *Tempest 2000*.

The Household on Marl Street has hired you to put the stones back into its panels. The letters are very polite. The wallpaper used to be twenty-one inches wide.

![Title screen](docs/title.jpg)

> **Warning:** flashing light, distressing imagery, and sudden loud jumpscares on the hardest levels. Both can be turned off in Options.

## Play

Download the latest Windows zip from Releases, unzip it, and run `MysticInlay.exe` with the `data` folder beside it. It needs 64-bit Windows 10 or 11 and OpenGL 2.1. Headphones are recommended.

| ![A panel, with company](docs/panel.jpg) | ![The Well](docs/well.jpg) |
|---|---|
| ![The procession](docs/procession.jpg) | ![What did you see?](docs/question.jpg) |

## Modes

- **The commission**: 28 panels, four walls, four wardens, four Wells, three endings.
- **The long gallery**: endless rooms, each one designed for you by the Architect.
- **The Well**: an endless descent. Drop stones down the web, close the rings, keep what lives there off the rim.
- **Tonight's panel**: the same opening room for everybody, each day.

## Controls

| On the panel | |
|---|---|
| Left click or drag | pick up a stone, set a stone |
| Right click, mouse wheel | turn it |
| F, middle click | flip it |
| Space | keep a stone in your palm |
| 1 / 2 / 3 / 4 | needle, hammer, bell jar, egg timer |
| Esc / F11 | pause and help / full screen |

| In the Well | |
|---|---|
| Mouse, Left/Right | move round the rim |
| Left click | drop the stone |
| Right click, mouse wheel | turn it |
| Space | jump, once you may lift |
| E, middle click | ring the bell |

Set stones on the beat to build a chain. Three touching stones of one colour make a vein. If the belt fills, you lose a wick.

## The Architect

The gallery is built by a small neural network and a bandit that run entirely on your computer. They learn how long each stone takes you, what you throw away and what you say you saw. For every room the Architect designs twelve candidates, plays each one twice as you, and hangs the one closest to the tension it wants. *Options > Forget everything about me* wipes it.

## Building

See [BUILDING.md](BUILDING.md).

## Licence

Copyright (c) 2026 Vanishing Crystals. All rights reserved.

This is not open-source software. You may download the official release and play it. You may not copy, modify, redistribute, sell or reuse the game, its code, art, text, music or sound without written permission. The full terms are in [LICENSE](LICENSE).

Third-party components keep their own licences, listed in [THIRD-PARTY.txt](THIRD-PARTY.txt).
