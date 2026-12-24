# Muppet RaceMania for PC

The game's own C code (src/), compiled for Windows. Nothing in src/ is changed, so it still matches the PS1 original.
No game files are included: the program reads everything from the player's own disc image (USA, SLUS-01237).

## Build
- `python3 port/build.py` makes `port/out/MuppetRaceMania.exe`. Needs `gcc-mingw-w64-i686` and SDL2: unpack
  SDL2-devel-2.30.9-mingw.tar.gz (from SDL's GitHub releases) into `port/sdl/`:
  `mkdir -p port/sdl && tar xzf SDL2-devel-2.30.9-mingw.tar.gz -C port/sdl --strip-components=1`
- `python3 port/build.py test` makes `port/out/mrm_test` for Linux: no window, runs as fast as it can. Needs `gcc-multilib`.
  - `mrm_test DISC.bin -t` compares the PC routines with the original machine code on random input.
  - `VERIFY=1 mrm_test DISC.bin -s script.txt -n 5000` plays the game and runs every drawing routine twice, as PS1 code and as C.
  - `-e 60 -o DIR` saves pictures, `-w x.wav` records sound, `COURSE=8` picks the demo's course, `MONKEY=1` mashes buttons.

## How it works
- **Memory:** the PS1's 2 MB sits at its usual address (0x80000000), so the game's data loads from the disc as it is and all pointers
  in it work. This needs a 32-bit program. Memory above the first 2 MB (up to 8) is free for new things.
- **Functions:** a jump to the PC version is written at each function's PS1 address, for pointers to functions in the data.
- **Waiting:** things the PS1 did in the background (screen refresh, disc, sound) are done in `vblank()` in lib_graph.c.
- **patches.py** lists the few lines of the game that only worked because of how a PS1 behaves. They are changed in a copy.
- **nullptr.c:** the game reads through an empty pointer in one place (the wobble in menus, where there is no camera).

| File | What it replaces |
|---|---|
| src/gpu.c | the graphics chip |
| src/gte.c | the 3D maths chip |
| src/snd.c | the sound chip, Sony's sound library, music from the disc |
| src/mdec.c | the movie decoder |
| src/cd.c | the disc drive (.chd, .cue/.bin, or a disc stuck on the end of the program) |
| chdr/ | libchdr, a free library that reads .chd files |
| bundle.py | `port/bundle.py DISC.chd OUT.exe` makes one program with the disc inside. For the disc's owner only, not for sharing |
| src/pad_card.c | controllers and memory cards |
| src/lib_graph.c, lib_math.c | the rest of Sony's library |
| src/plat_sdl.c | the Windows side: window, keys, gamepads, speed |
| draw/ | the 57 hand-written drawing routines (asm/main.s), in C |

draw/model.c draws the track and cars. In the original that was 12,500 instructions, one copy for every kind of shape.

## Changing the game
Edit the C in src/ and run `python3 port/build.py`. Functions can be any size here. (The PS1 build, `./build.sh`, still has the size limit.)

## Not done
- Echo is left out: the game switches it on but never picks an echo type.
- Widescreen, higher resolution, 60 pictures a second.
