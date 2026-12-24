#!/usr/bin/env python3
"""Triage: compile each function's raw m2c draft (scratch/FUNC/m2c.c) and score it against the game.

usage: autotry.py FUNC...      (or: autotry.py --all-scratch)
Writes scratch/FUNC/auto.c and prints "FUNC size result" lines. A draft that compiles and matches is
only a candidate: check it with verify.py before calling it done.
"""
import os, re, subprocess, sys, types

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import match  # noqa: E402

ROOT = match.ROOT
PRELUDE = '''typedef unsigned char u8; typedef unsigned short u16; typedef unsigned int u32;
typedef signed char s8; typedef short s16; typedef int s32; typedef int M2C_UNK;
typedef float f32; typedef double f64;
#define M2C_FIELD(expr, type, offset) (*(type)((char *)(expr) + (offset)))
#define M2C_ERROR(x) 0
#define M2C_BREAK(x)
#define M2C_UNALIGNED32(x) (x)
'''


def prepare(fn):
    d = os.path.join(ROOT, 'scratch', match.OVL and 'ovl_' + match.OVL or '', fn)
    src = open(os.path.join(d, 'm2c.c')).read()
    info = open(os.path.join(d, 'info.txt')).read()
    gp = re.search(r'via \$gp[^:]*: *(.*)', info).group(1).replace(',', ' ').split()
    for g in gp:
        src = re.sub(r'^extern (.*\b%s\b.*;)' % g, r'\1', src, flags=re.M)
    src = src.replace('? ', 'M2C_UNK ')
    path = os.path.join(d, 'auto.c')
    open(path, 'w').write(PRELUDE + src)
    return path


def score(fn):
    try:
        path = prepare(fn)
    except Exception as e:  # noqa
        return 'noprep'
    r = subprocess.run([sys.executable, os.path.join(ROOT, 'tools', 'match.py'), path, fn, '-G8', '--asG', '0'],
                       capture_output=True, text=True, timeout=120)
    line = (r.stdout.strip().split('\n') or [''])[0]
    if line.startswith('MATCH'):
        return 'MATCH'
    m = re.match(r'DIFF \S+: (\d+) of (\d+) instructions differ \(target (\d+), got (\d+)\)', line)
    if m:
        return 'DIFF %s/%s got%s' % (m.group(1), m.group(3), m.group(4))
    return 'FAIL'


def main():
    fns = sys.argv[1:]
    for fn in fns:
        print(fn, match.func_size(fn), score(fn), flush=True)


if __name__ == '__main__':
    main()
