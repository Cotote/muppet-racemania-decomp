#!/usr/bin/env python3
"""Try merging pairs of same-typed locals (the original code often reuses one variable for several jobs).
usage: varmerge.py FILE.c FUNC [--apply A,B]
For each pair (a, b) of locals declared with the same type at the top of FUNC, renames b to a in the body,
drops b's declaration, compiles and prints the LCS score (adiff --lcs) if it is not worse than the base.
CHECK THE RESULT BY HAND: a merge is only valid if the two variables' lifetimes do not overlap."""
import re, subprocess, sys, itertools, os
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
src, func = sys.argv[1], sys.argv[2]
s = open(src).read()
fs = s.index('void ' + func) if ('void ' + func) in s else s.index(func + '(')
body0 = s.index('{', fs) + 1
end = s.index('\n}\n', body0)
body = s[body0:end]
decls = {}
for m in re.finditer(r'^    ((?:unsigned |signed )?[A-Za-z_]\w*)\s+([^;=(]*);$', body, re.M):
    ty = m.group(1)
    for n in m.group(2).split(','):
        n = n.strip()
        if n.startswith('*') or '[' in n:
            continue
        decls[n] = ty
def score(text):
    open('/tmp/varmerge_try.c', 'w').write(text)
    o = subprocess.run([sys.executable, os.path.join(ROOT, 'tools/adiff.py'), '/tmp/varmerge_try.c', func,
                        '-G', '8', '--asG', '0', '--lcs'], capture_output=True, text=True).stdout.split('\n')
    try:
        return int(o[1].split()[1])
    except Exception:
        return -1
def merge(a, b):
    nb = re.sub(r'\b%s\b' % re.escape(b), a, body)
    # remove the now-duplicate declaration of a
    nb = re.sub(r'(^    %s\s+[^;]*?)\b%s\b\s*,\s*' % (re.escape(decls[b]), a), r'\1', nb, count=1, flags=re.M)
    nb = re.sub(r',\s*\b%s\b(\s*[,;])' % a, r'\1', nb, count=0) if nb.count(' %s;' % a) > 1 else nb
    return s[:body0] + nb + s[end:]
if '--apply' in sys.argv:
    a, b = sys.argv[sys.argv.index('--apply') + 1].split(',')
    sys.stdout.write(merge(a, b)); sys.exit()
base = score(s)
print('base', base, flush=True)
for a, b in itertools.permutations(decls, 2):
    if decls[a] != decls[b]:
        continue
    t = merge(a, b)
    sc = score(t)
    if sc >= base:
        print('%s <- %s: %d%s' % (a, b, sc, ' *' if sc > base else ''), flush=True)
