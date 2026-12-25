# How it works

Neither game is emulated.

- **Odyssey** runs as [Super Odyssey PC Recomp](https://github.com/Simon3Sarkis/super-odyssey-pc-recomp), a static recompilation of version 1.4.1.
- **Mario 64** is the decompiled game, built on your PC as a normal Windows library (`sm64core.dll`). It runs its own logic at 30 steps a second: Mario, enemies, stars, coins, doors. The picture in between is filled in.
- **`winmm.dll`** sits between the two. It loads into the Odyssey port, feeds your controller to Mario 64, and puts Odyssey's Mario, camera, stars and health where Mario 64 says they are. It also plays Mario 64's music and his live sound effects.

## What the builder does

1. Checks your ROM (US version, any byte order) and your Odyssey files.
2. Downloads the source of [Render96ex](https://github.com/Render96/Render96ex) at a fixed commit. This is the only download.
3. Takes pictures, sounds and texts out of your ROM and compiles Mario 64.
4. Reads the levels, turns them into Odyssey's formats and gives them collision, lights and objects.
5. Plays Mario 64's music once and records it.
6. Puts it all in a copy of your Odyssey folder. The big files are hard links where possible, so they take no extra room.

Everything stays on your PC. If a step fails, `build-log.txt` says why.

## What is in the download

Our own source, a private copy of Python with numpy, Pillow, PyYAML and oead, and a small C compiler (GCC from [w64devkit](https://github.com/skeeto/w64devkit) 2.12.1). Their licenses are in the `python` and `compiler` folders. No ROM, no level, model, texture, sound or save from either game.

## Building the download yourself

`tools/builder/pack.py` makes the setup program. It stops if it finds a file that looks like it came from one of the games. It expects a cut-down w64devkit in `external/cc/small`, the full one in `external/cc/w64devkit`, and a virtual environment with the four Python packages in `.venv`.
