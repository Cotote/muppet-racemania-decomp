#!/usr/bin/env python3
"""Wrap one simple statement line at a time in `do { ... } while (0);` and report diff counts.
The extra loop notes change gcc 2.7's register priorities (refs inside count double).
usage: dowrap.py FILE.c FUNC"""
import re, subprocess, sys, os
f, func = sys.argv[1], sys.argv[2]
R = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
L = open(f).read().split('\n')
start = next(i for i, l in enumerate(L) if re.match(r'^\w.*\b%s\(' % func, l) and not l.rstrip().endswith(';'))
res = []
for i in range(start + 1, len(L)):
    l = L[i]
    st = l.strip()
    if not st.endswith(';') or st.startswith(('for', 'do', '}', 'return', 'case', 'default', 'break', 'continue', 'goto')):
        continue
    if re.match(r'^(int|short|char|u8|s8|u16|s16|u32|s32|unsigned|signed|long|[A-Z]\w*\s*\*?\s*\w+\s*[,;\[])', st):
        continue
    ind = l[:len(l) - len(l.lstrip())]
    T = L[:]
    T[i] = ind + 'do { ' + st + ' } while (0);'
    open('/tmp/dowrap_v_%s.c' % func, 'w').write('\n'.join(T))
    o = subprocess.run(['python3', os.path.join(R, 'tools/match.py'), '/tmp/dowrap_v_%s.c' % func, func, '-G8', '--asG', '0'],
                       capture_output=True, text=True).stdout.split('\n')[0]
    n = 0 if o.startswith('MATCH') else (int(o.split()[2]) if o.startswith('DIFF') else 9999)
    res.append((n, i + 1, st))
    if n == 0:
        open('/tmp/dowrap_WIN_%s_%d.c' % (func, i + 1), 'w').write('\n'.join(T))
for r in sorted(res)[:8]:
    print(r)
