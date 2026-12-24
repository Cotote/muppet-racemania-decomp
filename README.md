# Muppet RaceMania decompilation

The C code of **Muppet RaceMania** (PlayStation, USA version, SLUS-01237), decompiled. It builds the game's three program files
byte for byte identical to the ones on the disc.

**No game files are included.** You need your own copy of the game to build anything. This is a fan project for learning and
preservation, and has nothing to do with the game's makers or owners.

## Setup (Linux)
1. `apt install binutils-mipsel-linux-gnu cpp` and `pip install splat64[mips] spimdisasm`
2. Compiler: [decompals/old-gcc](https://github.com/decompals/old-gcc) release 0.17, unpack `gcc-2.7.2-psx` into `tools/gcc/2.7.2/`
3. `git clone https://github.com/mkst/maspsx tools/maspsx`
4. Take the program files off your disc (a raw .bin image with 2352-byte sectors):
   `python3 tools/extract_overlays.py DISC.bin`
5. Make the listings in `asm/` (data, Sony's library and the hand-written drawing code; not included, because they come straight from the game):
   ```
   python3 -m splat split slus_012.37.yaml
   python3 -m splat split overlays/memory.yaml
   python3 -m splat split overlays/fmv.yaml
   ```
6. `./build.sh`

`getfunc.py`, `adiff.py` and `perm.sh` are only for matching work and also want [m2c](https://github.com/matt-kempster/m2c),
[asm-differ](https://github.com/simonlindholm/asm-differ) and [decomp-permuter](https://github.com/simonlindholm/decomp-permuter) in `tools/`.

## Use
- `./build.sh` — **builds the three program files from the C code** into build/ and compares them with the originals. About 30
  seconds the first time; after that only changed files are compiled. `./build.sh fmv` builds just one (`main`, `memory`, `fmv`),
  `--clean` starts from nothing. If something differs, it names the function.
  - To try a change: edit a file in src/ and build again. A function may get smaller, but not bigger than the original; the build
    says by how many bytes it is over.
  - Variables and tables are not in the C files: they come from the listings in asm/. So do Sony's library and the
    hand-written drawing code.
- `python3 tools/match.py src/matched/func_X.c func_X -G8 --asG 0` — compare one function (address fields masked).
- `python3 tools/verify.py src/matched/func_X.c func_X -G8 --asG 0` — strict check: every byte at the real address.

## PC version
`port/` turns the same C code into a Windows program. You need your own disc image to play: see [port/README.md](port/README.md).

## Other Muppet RaceMania projects
- [vyxaloe/muppet-racemania-decomp](https://github.com/vyxaloe/muppet-racemania-decomp) came first (6 December 2026): a matching
  decompilation of the main program. This one also covers the game's other two program files, the memory card screen and the
  movie player, so all of the game's C code is here. It also has a PC version built from that code.
- [TekRantGaming/muppet-racemania-recompiled](https://github.com/TekRantGaming/muppet-racemania-recompiled): a PC port by static recompilation.
- [Ray-m-w/RustMania-Racing](https://github.com/Ray-m-w/RustMania-Racing): a rewrite from scratch in Rust.

## What we know
- **$gp model:** only variables *defined in the same C file* use $gp. Every file builds with
  `-G8 --asG 0`, and each file defines the module variables it reaches via $gp. All matched files use this.
- The two disc files were built with `-G0` instead (no $gp at all). Set `MRM_OVL=memory` or `MRM_OVL=fmv` to point match.py,
  verify.py, adiff.py, getfunc.py and autotry.py at one of them, and pass `-G0 --asG 0`. Their splat settings are overlays/*.yaml.
- See WORKFLOW.md for the full matching workflow and lessons.
- Big functions: `tools/adiff.py` (aligned diff) is the main tool. Register mismatches often mean the original
  reused a scratch variable (here `nx`/`nz` double as camera-distance temps).
- Compiler: **GCC 2.7.2 + maspsx (ASPSX 2.56), -O2 -G8**, GNU as -G0.
- `char` must be written as `signed char` where it matters.
- 0x80010000–0x8001F94C is hand-written assembly (renderer); 0x8001F94C–0x80020150 is a data table;
  0x80093214 onward is Sony's library.

## Status
- **All of the game's C code on the disc is decompiled**: 472 functions, plus four small assembly routines (below). The three files build byte for byte identical.

  | program | folder | functions | bytes of code |
  |---|---|---|---|
  | main program (SLUS_012.37) | src/matched/ | 402 | 453,764 |
  | memory card screen (MEMORY.BIN) | src/ovl_memory/ | 33 | 18,752 |
  | movie player (FMV.BIN) | src/ovl_fmv/ | 37 | 10,856 |

  Not included: the 3D drawing routines at 0x80010000-0x8001F94C, which the authors wrote by hand in assembly (there was never any C),
  Sony's own library code, and the data (pictures, tables, text).
- `python3 tools/verify_all.py` re-checks the functions one by one. 55 small helpers have no entry of their own in the listings, so it counts
  421 (four of them assembly); the helpers are covered by the build.
- **No compiler tricks are left**: no register pins, no filler asm, no fake `volatile`. The `volatile`s that remain are the
  vsync/flip counters, which an interrupt really changes. About 20 functions have a plain unused local, which is ordinary C.
  Nothing is marked FAKE any more.
  Where the bytes cannot tell which of several wordings the original used, the file says so (e.g. func_8007F03C).
- Four small routines are kept as `__asm__` blocks (2,496 bytes, not counted above). 20150, 20288 and 203F0 were certainly written in
  assembly: they save registers k0/k1, which the compiler never touches. 203BC almost certainly was too, but it isn't proven: C with
  inline GTE instructions gives the same bytes. Each file says how we know. 203F0 is the RNC ProPack unpacker, with a readable C version in docs/rnc2_unpack.c.
- Names: names.txt lists 777 names with how sure each one is (exact / clear / guess). include/names.h is generated from it, so the
  files still match by address. To change a name: edit names.txt, then run `python3 tools/names.py header`.
- The two disc files have their own lists, names_memory.txt and names_fmv.txt: both files load at the same address (0x800E3DD8), so
  one address means different things in each. FMV.BIN's error messages gave 14 of the original function names.
- Some files hold several functions (hidden helpers inside a listed size, and splat's split-off tails as `func_B = func_A + OFF`).
- Search tools: tools/chsearch.py (anneal over marked choices in a template), tools/mtxsearch.py (rotation-matrix
  builders), tools/prio.py (GCC register priorities per variable).
- include/: common.h (basic types, MATRIX) and libgpu.h (Sony LIBGPU macros: addPrim, setPolyFT4, ...).
- tools/autotry.py (score raw m2c drafts), tools/show.sh (draft + first diffs), tools/promote.py (verify
  and save), tools/verify_all.py (re-check every function in every matched file, tails included; `/* verify-rodata: ADDR */`
  tags), tools/asmwrap.py (hand-written asm -> `__asm__` C file), adiff.py `--ops` (structure-only score).
- WORKFLOW.md has the method and every lesson learned so far.
- tools/mergehc.py: hill-climb on the exact word count using only natural edits (best tool for the last few words).
- The build uses the C code (tools/build.py). All three files come out identical to the originals.
