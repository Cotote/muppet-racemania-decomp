#!/usr/bin/env python3
"""Like lineperm.py but scores by adiff aligned-equal count (negated: lower is better). Use when lengths differ.
usage: lineperm_aligned.py FILE.c FUNC FIRST LAST [extra adiff args]"""
import itertools, subprocess, sys, os
from concurrent.futures import ThreadPoolExecutor
f, func, a, b = sys.argv[1], sys.argv[2], int(sys.argv[3]), int(sys.argv[4])
L = open(f).read().splitlines(True)
blk = L[a - 1:b]
R = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
def run(pm):
    s = ''.join(L[:a - 1] + [blk[k] for k in pm] + L[b:])
    fn = '/tmp/lpa_%s_%s.c' % (func, ''.join(map(str, pm)))
    open(fn, 'w').write(s)
    o = subprocess.run(['python3', os.path.join(R, 'tools/adiff.py'), fn, func, '-G', '8', '--asG', '0'] + sys.argv[5:], capture_output=True, text=True).stdout.splitlines()
    o = [l for l in o if 'aligned-equal' in l]; o = o[0] if o else 'error'
    return (-int(o.split('aligned-equal ')[1].split()[0]) if 'aligned' in o else 0), pm, fn
with ThreadPoolExecutor(2) as ex:
    r = sorted(ex.map(run, itertools.permutations(range(len(blk)))))
for n, pm, fn in r[:5]:
    print(n, pm, fn)
