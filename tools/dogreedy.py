#!/usr/bin/env python3
"""Greedy do{}while(0) wrapping: repeatedly wrap the single statement that lowers match.py's diff count most,
until nothing helps. Writes the best file to /tmp/greedy_FUNC.c and reports each step.
usage: dogreedy.py FILE.c FUNC [MAXSTEPS]"""
import re, subprocess, sys, os
f, func = sys.argv[1], sys.argv[2]
maxsteps = int(sys.argv[3]) if len(sys.argv) > 3 else 4
R = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
tmp = '/tmp/greedy_v_%s.c' % func
def score(text):
    open(tmp, 'w').write(text)
    o = subprocess.run(['python3', os.path.join(R, 'tools/match.py'), tmp, func, '-G8', '--asG', '0'],
                       capture_output=True, text=True).stdout.split('\n')[0]
    return 0 if o.startswith('MATCH') else (int(o.split()[2]) if o.startswith('DIFF') else 9999)
L = open(f).read().split('\n')
cur = score('\n'.join(L))
print('base', cur, flush=True)
start = next(i for i, l in enumerate(L) if re.match(r'^\w.*\b%s\(' % func, l) and not l.rstrip().endswith(';'))
for step in range(maxsteps):
    best = (cur, None)
    for i in range(start + 1, len(L)):
        st = L[i].strip()
        if not st.endswith(';') or st.startswith(('for', 'do', '}', 'return', 'case', 'default', 'break', 'continue', 'goto')):
            continue
        if re.match(r'^(int|short|char|u8|s8|u16|s16|u32|s32|unsigned|signed|long|[A-Z]\w*\s*\*?\s*\w+\s*[,;\[])', st):
            continue
        ind = L[i][:len(L[i]) - len(L[i].lstrip())]
        T = L[:]
        T[i] = ind + 'do { ' + st + ' } while (0);'
        n = score('\n'.join(T))
        if n < best[0]:
            best = (n, i, T)
    if best[1] is None:
        break
    cur, i, L = best
    print('step', step, 'line', i + 1, '->', cur, flush=True)
    open('/tmp/greedy_%s.c' % func, 'w').write('\n'.join(L))
    if cur == 0:
        print('MATCHED', flush=True)
        break
