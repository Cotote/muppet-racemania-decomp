#!/usr/bin/env python3
"""Opcode-level diff (ignores registers) of one call-delimited section: shows where target and compiled differ in shape.
usage: secdiff.py FILE.c FUNC SECTION"""
import subprocess, sys, re, os, difflib
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
out = subprocess.run([sys.executable, os.path.join(ROOT, 'tools', 'match.py'), '-s', '-G', '8', '--asG', '0', sys.argv[1], sys.argv[2]],
                     capture_output=True, text=True).stdout.split('\n')
T, G = [], []
for l in out[2:]:
    mm = re.match(r'[* ]\s*[0-9a-f]+\s+(.*?)\s{3,}(.*)$', l)
    if not mm:
        mm2 = re.match(r'[* ]\s*[0-9a-f]+\s+(\S.*)$', l)
        if mm2 and mm2.group(1).strip() not in ('-',): T.append(mm2.group(1).strip())
        continue
    t, g = mm.group(1).strip(), mm.group(2).strip()
    if t and t != '-': T.append(t)
    if g and g != '-': G.append(g)
def sec(L, k):
    out, cur = [], []
    for ins in L:
        cur.append(ins)
        if ins.split()[0] == 'jal':
            out.append(cur); cur = []
    out.append(cur)
    return out[k]
k = int(sys.argv[3])
a, b = sec(T, k), sec(G, k)
def norm(x):
    op = x.split()[0]
    args = x.split()[1] if len(x.split()) > 1 else ''
    args = re.sub(r'\$\d+', 'R', args)
    args = re.sub(r'0x[0-9a-f]+', 'N', args)
    return op + ' ' + args
sm = difflib.SequenceMatcher(None, [norm(x) for x in a], [norm(x) for x in b], autojunk=False)
for tag, i1, i2, j1, j2 in sm.get_opcodes():
    if tag == 'equal':
        print('   ... %d same' % (i2 - i1))
        continue
    for i in range(max(i2 - i1, j2 - j1)):
        x = a[i1 + i] if i1 + i < i2 else ''
        y = b[j1 + i] if j1 + i < j2 else ''
        print('%s %-36s %s' % (tag[0], x, y))
