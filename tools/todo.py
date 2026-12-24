#!/usr/bin/env python3
"""List not-yet-matched game functions (not in src/wip, not in tools/skip.txt) by size.
usage: todo.py [MIN] [MAX]"""
import os, re, sys, glob
import names
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
src = open(os.path.join(ROOT, 'asm/main.s')).read() + open(os.path.join(ROOT, 'asm/main2.s')).read()
funcs = [(n, int(s, 16)) for n, s in re.findall(r'^nonmatching (\w+), 0x([0-9A-F]+)', src, re.M)]
done = set()
for f in glob.glob(os.path.join(ROOT, 'src/matched/*.c')):
    t = names.expand(open(f).read())
    done |= set(re.findall(r'\.globl (func_[0-9A-F]{8})', t))
    done |= set(re.findall(r'^\w[^;=\n]*?\b(func_[0-9A-F]{8})\s*\([^;]*\)\s*\{', t, re.M | re.S))
skip = set(os.path.basename(f)[:-2] for f in glob.glob(os.path.join(ROOT, 'src/wip/*.c')))
sk = os.path.join(ROOT, 'tools/skip.txt')
if os.path.exists(sk):
    skip |= set(l.split()[0] for l in open(sk) if l.strip() and not l.startswith('#'))
lo = int(sys.argv[1]) if len(sys.argv) > 1 else 0
hi = int(sys.argv[2]) if len(sys.argv) > 2 else 10**9
game = [(n, s) for n, s in funcs if n.startswith('func_') and 0x8001F94C <= int(n[5:], 16) < 0x80093214]
tot = sum(s for n, s in game); d = sum(s for n, s in game if n in done)
print('done %d funcs, %.1f%%; 60%% needs %d more bytes; 65%% needs %d' % (len([1 for n, s in game if n in done]), 100 * d / tot, tot * 60 // 100 - d, tot * 65 // 100 - d))
c = sorted((s, n) for n, s in game if n not in done and n not in skip and lo <= s <= hi)
print(' '.join('%s:%d' % (n[5:], s) for s, n in c))
