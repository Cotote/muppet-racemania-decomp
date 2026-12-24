#!/bin/sh
# look.sh FUNC : info + m2c draft (trimmed) + asm
f=$1
head -4 scratch/$f/info.txt
sed -n "/^[a-z].*$f(/,\$p" scratch/$f/m2c.c | grep -v "^    [su][0-9]* [a-z_0-9]*;\|^    void \*[a-z_0-9]*;\|^    M2C\|^$"
echo ---- ; sed -n '/glabel/,$p' scratch/$f/in.s | cut -c32- | grep -v "^\s*$" | sed 's/^\*\/  //'
