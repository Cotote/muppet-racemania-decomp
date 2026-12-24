#!/usr/bin/env python3
"""Compare instruction counts between calls (jal) and branches-to-return, target vs compiled.
usage: sections.py FILE.c FUNC"""
import subprocess, sys, re, os
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
out = subprocess.run([sys.executable, os.path.join(ROOT, 'tools', 'match.py'), '-s', '-G', '8', '--asG', '0', sys.argv[1], sys.argv[2]],
                     capture_output=True, text=True).stdout.split('\n')
T, G = [], []
for l in out[2:]:
    m = re.match(r'^[* ]\s*([0-9a-f]+)\s+(\S+)\s*(.*?)\s{2,}(\S+)?', l)
    if not m:
        continue
    parts = l[1:].split()
    # columns: addr, target insn..., compiled insn... ; split on the big gap
    body = l[1:]
    mm = re.match(r'\s*[0-9a-f]+\s+(.*?)\s{3,}(.*)$', body)
    if not mm:
        mm2 = re.match(r'\s*[0-9a-f]+\s+(.*)$', body)
        if mm2: T.append(mm2.group(1).split()[0])
        continue
    t, g = mm.group(1).strip(), mm.group(2).strip()
    if t and t != '-': T.append(t.split()[0])
    if g and g != '-': G.append(g.split()[0])
def secs(L):
    r, n = [], 0
    for op in L:
        n += 1
        if op == 'jal':
            r.append(n); n = 0
    r.append(n)
    return r
print('target', len(T), secs(T))
print('mine  ', len(G), secs(G))

if len(sys.argv) > 3:
    k = int(sys.argv[3])
    from collections import Counter
    def sec(L, k):
        out, cur, n = [], [], 0
        for op in L:
            cur.append(op)
            if op == 'jal':
                out.append(cur); cur = []
        out.append(cur)
        return out[k]
    a, b = Counter(sec(T, k)), Counter(sec(G, k))
    print('section', k, 'target-only:', dict(a - b), 'mine-only:', dict(b - a))
