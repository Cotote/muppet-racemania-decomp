#!/bin/sh
# show.sh FUNC : m2c draft (trimmed) + first diffs of the raw draft
f=$1
cat scratch/$f/info.txt | head -2
grep -v "^typedef\|^#define\|^M2C_UNK func\|^$\|^s32 func.*extern\|^void func.*extern" scratch/$f/auto.c
python3 tools/match.py scratch/$f/auto.c $f -G8 --asG 0 2>&1 | grep -m${2:-6} '^\*\|failed\|error'
