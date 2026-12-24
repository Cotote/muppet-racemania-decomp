#!/usr/bin/env python3
"""paramsweep.py FILE FUNC [--rodata ADDR] [ROUNDS]
Coordinate-descent over the parameter types of FUNC (int/short/u16/u8/s8/unsigned int),
scored by the number of differing words from verify.py. Writes FILE.ps.c with the best."""
import re, subprocess, sys
f, func = sys.argv[1], sys.argv[2]
extra = []
if '--rodata' in sys.argv:
    i = sys.argv.index('--rodata'); extra = ['--rodata', sys.argv[i + 1]]
rounds = int(sys.argv[-1]) if sys.argv[-1].isdigit() else 2
src = open(f).read()
m = re.search(r'\b(void|int|short|u16|u8|s8|u32)\s+' + func + r'\(([^)]*)\)\s*\{', src)
head, params = m.group(0), m.group(2)
ps = [p.strip() for p in params.split(',')]
TYPES = ['int', 'short', 'u16', 'u8', 's8', 'unsigned int']
def split(p):
    mm = re.match(r'(.*?)(\**)\s*(\w+)$', p); return mm.group(1).strip(), mm.group(2), mm.group(3)
def build(ps):
    return src.replace(head, head.replace(params, ', '.join(ps)))
def score(t):
    open('/tmp/ps_try.c', 'w').write(t)
    v = subprocess.run(['python3', 'tools/verify.py', '/tmp/ps_try.c', func, '-G8', '--asG', '0'] + extra,
                       capture_output=True, text=True).stdout
    if v.startswith('EXACT'): return 0
    mm = re.search(r'(\d+) words', v); return int(mm.group(1)) if mm else 9999
best = score(build(ps)); print('base', best, flush=True)
for r in range(rounds):
    for i, p in enumerate(ps):
        ty, star, name = split(p)
        if star or ty in ('Racer', 'void'): continue
        for t in TYPES:
            if t == ty: continue
            q = list(ps); q[i] = '%s %s' % (t, name)
            v = score(build(q))
            if v < best:
                best, ps = v, q; print('->', best, ', '.join(ps), flush=True)
                if best == 0: break
        if best == 0: break
    if best == 0: break
open(f + '.ps.c', 'w').write(build(ps)); print('final', best)
