#!/bin/bash
# usage: compile.sh in.c -o out.o
set -e
D=$(cd "$(dirname "$0")/../../.." && pwd)   # perm.sh copies this file to scratch/FUNC/perm
IN="$1"; OUT="$3"
cpp -P -I$D/include -undef -nostdinc -D__GNUC__=2 -Dmips -D__mips__ "$IN" \
 | $D/tools/gcc/2.7.2/cc1 -O2 -G8 -mips1 -mcpu=3000 -fgnu-linker -mno-abicalls -mgpopt -msoft-float -quiet 2>/dev/null \
 | python3 $D/tools/maspsx/maspsx.py -G8 --aspsx-version 2.56 --expand-div \
 | mipsel-linux-gnu-as -EL -march=r3000 -mtune=r3000 -no-pad-sections -G0 -msoft-float -o "$OUT"
