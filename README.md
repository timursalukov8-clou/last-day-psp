# LAST DAY: PSP SURVIVAL 3D — prototype 0.2

A small native PSP homebrew prototype in low-poly style.

## Prototype features
- Third-person follow camera
- D-pad and analog movement
- Small abandoned settlement greybox
- One slow infected NPC that follows the player
- Health, food, and water status bars
- Two supply crates that restore food or water
- START exits to the PSP menu

## Controls
- D-pad or analog stick: move
- START: exit

## Build requirement
This folder contains source code, not a compiled EBOOT.PBP. A PSPDEV/PSPSDK
cross-compilation environment is required to build it. The official SDK docs
describe the PSP graphics libraries and build tools:
https://pspdev.github.io/pspsdk/

Typical build command in a configured PSPDEV environment:

```sh
make
```

The result is `EBOOT.PBP`. Put it in:

```text
PSP/GAME/LASTDAY/EBOOT.PBP
```

Then import/open the LASTDAY homebrew in PPSSPP.

## iPhone-only workflow
You can edit and upload these source files from Safari, but native PSP compilation
still needs a remote build environment. This ZIP does not contain a ready-to-run
PBP, and the source has not yet been compiled or tested on a PSP emulator.

## Next development milestones
1. Add real low-poly character and infected models.
2. Add collision against buildings and props.
3. Add a title screen and pause menu.
4. Add a larger map, more supplies, and simple quests.
5. Tune performance on actual PSP hardware.
