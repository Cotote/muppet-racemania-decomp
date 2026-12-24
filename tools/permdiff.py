#!/usr/bin/env python3
"""Show what a permuter output changed relative to its base: token-level diff of the function body.
usage: permdiff.py FUNC OUTPUT_DIR_NAME   (e.g. permdiff.py func_800609F4 output-940-1)"""
import sys, os, re, difflib
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
f, o = sys.argv[1], sys.argv[2]
d = os.path.join(ROOT, 'scratch', f, 'perm')
def body(path):
    t = open(path).read()
    m = re.search(r'^\w[^;\n]*\b%s\s*\([^;]*?\)\s*\{' % f, t, re.M | re.S)
    i = m.start()
    t = t[t.rfind('\n', 0, i):]
    toks = re.findall(r'[A-Za-z_]\w*|0[xX][0-9A-Fa-f]+|\d+|->|<<=|>>=|<<|>>|&&|\|\||[+\-*/%&|^!=<>]=|\+\+|--|\S', t)
    return [x for x in toks if x not in ('(', ')', '{', '}')]
a, b = body(os.path.join(d, 'base.c')), body(os.path.join(d, o, 'source.c'))
# drop redundant parens for comparison noise
sm = difflib.SequenceMatcher(None, a, b, autojunk=False)
for tag, i1, i2, j1, j2 in sm.get_opcodes():
    if tag == 'equal':
        continue
    ctx = ' '.join(a[max(0, i1 - 8):i1])
    print('[%s] ...%s | %s  =>  %s' % (tag, ctx, ' '.join(a[i1:i2]), ' '.join(b[j1:j2])))
