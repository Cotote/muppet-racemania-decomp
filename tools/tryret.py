#!/usr/bin/env python3
"""tryret.py FILE FUNC [--size N]: try void<->int return types on each extern prototype; report best."""
import re, subprocess, sys, itertools, os
f, fn = sys.argv[1], sys.argv[2]; extra = sys.argv[3:]
src = open(f).read()
protos = sorted(set(re.findall(r'^extern (void|int) (func_[0-9A-F]+)\(', src, re.M)))
def score(s):
    open('scratch/t/_tr.c', 'w').write(s)
    r = subprocess.run([sys.executable, 'tools/match.py', 'scratch/t/_tr.c', fn, '-G8', '--asG', '0'] + extra, capture_output=True, text=True)
    l = r.stdout.split('\n')[0]
    if l.startswith('MATCH'): return 0
    m = re.search(r'(\d+) of', l)
    return int(m.group(1)) if m else 9999
base = score(src); print('base', base)
best = (base, None)
for n in range(1, min(len(protos), 3) + 1):
    for combo in itertools.combinations(protos, n):
        s = src
        for t, name in combo:
            o = 'int' if t == 'void' else 'void'
            s = re.sub(r'^extern %s %s\(' % (t, name), 'extern %s %s(' % (o, name), s, flags=re.M)
        sc = score(s)
        if sc < best[0]:
            best = (sc, combo); print(sc, combo)
            if sc == 0:
                open(f + '.ret', 'w').write(s); print('MATCH -> ' + f + '.ret'); sys.exit(0)
