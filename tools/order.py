#!/usr/bin/env python3
"""order.py FILE FUNC START END [extra verify args...]
Hill-climb over the order of source lines START..END (1-based, inclusive): repeatedly try moving one
line to every other position in the block, keep any move that lowers verify.py's differing-word count.
Writes the best version to FILE.best.c. Only use on blocks of independent statements."""
import sys, subprocess, os
f, fn, a, b = sys.argv[1], sys.argv[2], int(sys.argv[3]), int(sys.argv[4])
extra = sys.argv[5:]
use_adiff = '--adiff' in extra
if use_adiff: extra.remove('--adiff')
R = os.path.dirname(os.path.abspath(__file__))
src = open(f).read().split('\n')
head, blk, tail = src[:a-1], src[a-1:b], src[b:]
tmp = f + '.ord.c'
def score(lines):
    open(tmp, 'w').write('\n'.join(head + lines + tail))
    if use_adiff:
        o = subprocess.run(['python3', R + '/adiff.py', tmp, fn, '-G', '8', '--asG', '0'], capture_output=True, text=True).stdout.split('\n')[0]
        try:
            t = int(o.split('target ')[1].split(',')[0]); g = int(o.split('got ')[1].split(',')[0]); e = int(o.split('aligned-equal ')[1].split(' ')[0])
            return (t - e) + abs(t - g)
        except Exception: return 10**6
    o = subprocess.run(['python3', R + '/verify.py', tmp, fn, '-G8', '--asG', '0'] + extra, capture_output=True, text=True).stdout.strip().split('\n')[-1]
    if 'NOT EXACT' in o:
        try: return int(o.split(':')[1].split()[0])
        except: return 10**6
    if 'EXACT' in o: return 0
    return 10**6
best = score(blk); print('start', best, flush=True)
improved = True
while improved and best:
    improved = False
    for i in range(len(blk)):
        for j in range(len(blk)):
            if i == j: continue
            c = blk[:]; x = c.pop(i); c.insert(j, x)
            s = score(c)
            if s < best:
                best, blk, improved = s, c, True
                print('better', best, 'moved line', i, '->', j, flush=True)
                open(f + '.best.c', 'w').write('\n'.join(head + blk + tail))
                if best == 0: break
        if best == 0 or improved: break
print('final', best)
