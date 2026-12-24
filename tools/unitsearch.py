#!/usr/bin/env python3
"""Random-restart hill climb over the order of statement *units* in a block (better than stmtsearch.py for
long init blocks, where GCC 2.7's scheduler flushes its pending memory refs every ~32 and the right
order is far from the current one).
usage: unitsearch.py FILE.c FUNC START_TEXT END_TEXT RESTARTS SEED [CONSTRAINTS]
The block is the lines after the line containing START_TEXT up to the line containing END_TEXT.
Units are separated by blank lines inside the block (put a run of lines that must stay together, like
eleven `= -1` stores, without blank lines between them); a block without blank lines = one unit per line.
CONSTRAINTS: "A<<B;C<<D" - the unit containing text A must come before the one containing B (read after
write!). Scores with adiff --strict (offsets count). Best version: FILE.c.unit.c"""
import os, random, re, subprocess, sys
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
src, func, start, end = sys.argv[1:5]
restarts, seed = int(sys.argv[5]), int(sys.argv[6])
cons = [c.split('<<') for c in sys.argv[7].split(';')] if len(sys.argv) > 7 and sys.argv[7] else []
random.seed(seed)
s = open(src).read()
a = s.index('\n', s.index(start)) + 1
b = s.rindex('\n', 0, s.index(end, a)) + 1
blk = s[a:b].rstrip('\n')
units = [u.strip('\n') for u in re.split(r'\n\s*\n', blk)] if re.search(r'\n\s*\n', blk) else blk.split('\n')
tmp = '/tmp/unitsearch_%d.c' % os.getpid()
def ok(o):
    for x, y in cons:
        ix = [k for k, u in enumerate(o) if x in u]; iy = [k for k, u in enumerate(o) if y in u]
        if ix and iy and ix[0] > iy[0]:
            return False
    return True
def score(o):
    t = s[:a] + '\n'.join(o) + '\n' + s[b:]
    open(tmp, 'w').write(t)
    r = subprocess.run([sys.executable, os.path.join(ROOT, 'tools/adiff.py'), tmp, func, '-G', '8', '--asG', '0', '--strict'],
                       capture_output=True, text=True).stdout.split('\n')[0]
    m = re.search(r'target (\d+), got (\d+), aligned-equal (\d+)', r)
    return (int(m.group(3)) * 2 - abs(int(m.group(1)) - int(m.group(2)))) if m else -1, t
best, _ = score(units)
print('base', best, '(%d units)' % len(units), flush=True)
for rs in range(restarts):
    cur = units[:]
    if rs:
        for _ in range(100):
            random.shuffle(cur)
            if ok(cur):
                break
    cs, _ = score(cur)
    for it in range(30 * len(units)):
        c = cur[:]
        i, j = random.sample(range(len(c)), 2)
        x = c.pop(i); c.insert(j, x)
        if not ok(c):
            continue
        sc, t = score(c)
        if sc >= cs:
            cs, cur = sc, c
            if sc > best:
                best = sc
                print(rs, it, sc, flush=True)
                open(src + '.unit.c', 'w').write(t)
print('final', best)
