#!/bin/sh
# perm.sh FUNC FILE.c [SECONDS] [JOBS] : run decomp-permuter in scratch/FUNC/perm (background-friendly)
f=$1; src=$2; t=${3:-420}; j=${4:-4}
R=$(cd "$(dirname "$0")/.." && pwd); src=$(realpath "$src"); P=$R/scratch/$f/perm
rm -rf $P; mkdir -p $P
cp $R/tools/perm_template/compile.sh $R/tools/perm_template/settings.toml $P/
sed -i "s/func_800632BC/$f/" $P/settings.toml
(cat $R/tools/perm_template/target_head.s; cat $R/scratch/$f/in.s) > $P/target.s
cd $P && mipsel-linux-gnu-as -EL -march=r3000 -mtune=r3000 -no-pad-sections -G0 -I $R/include -o target.o target.s 2>/dev/null
cpp -P -I$R/include $src > base.c
mkdir -p bin; ln -sf "$(which mipsel-linux-gnu-objdump)" bin/mips-linux-gnu-objdump; export PATH=$P/bin:$PATH
timeout $t python3 $R/tools/decomp-permuter/permuter.py . -j$j --stop-on-zero > perm.log 2>&1
grep -o "base score = [0-9]*" perm.log | head -1; ls | grep output | sort -t- -k2 -n | head -3
