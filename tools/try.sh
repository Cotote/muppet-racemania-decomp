#!/bin/sh
# try.sh FUNC : test FUNC.c under the usual flag combos, report the best
f=$1; best=""
for G in 8 0; do for O in -O2 -O1; do
  r=$(python3 ../../tools/match.py $f.c $f -G$G --opt=$O 2>&1 | head -1)
  case "$r" in MATCH*) echo "$r  [-G$G $O]"; exit 0;; esac
  best="$best\n$r  [-G$G $O]"
done; done
printf "$best\n" | sed '/^$/d' | sort -t: -k2 -n | head -2
