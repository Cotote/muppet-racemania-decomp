#!/usr/bin/env python3
"""Hill-climb the order of simple statements in a block (random moves, keep if not worse).
usage: stmtsearch.py FILE.c FUNC START_LINE_TEXT END_LINE_TEXT [ITERS] [SEED] [CONSTRAINTS]
CONSTRAINTS: "A<<B;C<<D" - the line containing text A must stay before the line containing B (keeps the C valid:
put every read-after-write pair here, or the search will happily "match" by reading a field before it is set).
The block is the lines after the line containing START up to (not including) the line containing END.
Each line is one movable unit. Writes the best version to FILE.stmt.c and prints improvements."""
import os, random, re, subprocess, sys
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
src, func, start, end = sys.argv[1:5]
iters = int(sys.argv[5]) if len(sys.argv) > 5 else 300
random.seed(int(sys.argv[6]) if len(sys.argv) > 6 else 1)
s = open(src).read()
a = s.index('\n', s.index(start)) + 1
b = s.rindex('\n', 0, s.index(end, a)) + 1
units = s[a:b].rstrip('\n').split('\n')
cons = [c.split('<<') for c in sys.argv[7].split(';')] if len(sys.argv) > 7 and sys.argv[7] else []
def ok(order):
    for x, y in cons:
        ix = [k for k, u in enumerate(order) if x in u]
        iy = [k for k, u in enumerate(order) if y in u]
        if ix and iy and ix[0] > iy[0]:
            return False
    return True
tmp = '/tmp/stmtsearch_%d.c' % os.getpid()
def score(order):
    t = s[:a] + '\n'.join(order) + '\n' + s[b:]
    open(tmp, 'w').write(t)
    o = subprocess.run([sys.executable, os.path.join(ROOT, 'tools', 'adiff.py'), tmp, func, '-G', '8', '--asG', '0'],
                       capture_output=True, text=True).stdout.split('\n')[0]
    m = re.search(r'target (\d+), got (\d+), aligned-equal (\d+)', o)
    if not m:
        return -1, t
    return int(m.group(3)) * 2 - abs(int(m.group(1)) - int(m.group(2))), t
best, bt = score(units)
print('base', best, flush=True)
cur = units[:]
for it in range(iters):
    c = cur[:]
    i, j = random.sample(range(len(c)), 2)
    x = c.pop(i)
    c.insert(j, x)
    if not ok(c):
        continue
    sc, t = score(c)
    if sc >= best:
        if sc > best:
            print(it, sc, flush=True)
            open(src + '.stmt.c', 'w').write(t)
        best, cur = sc, c
print('final', best)
