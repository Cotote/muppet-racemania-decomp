#!/usr/bin/env python3
"""localsweep.py FILE FUNC [--rodata ADDR] — coordinate descent over the types of simple local scalar
declarations (one variable per line or comma lists are split), scored by verify.py word diffs."""
import re, subprocess, sys
f, func = sys.argv[1], sys.argv[2]
extra = ['--rodata', sys.argv[sys.argv.index('--rodata') + 1]] if '--rodata' in sys.argv else []
src = open(f).read()
start = src.index(func + '(')
body_start = src.index('{', start) + 1
TYPES = ['int', 'short', 'u16', 'unsigned short', 'u8', 's8', 'unsigned int']
decl_re = re.compile(r'^(    )(int|short|u16|u8|s8|unsigned short|unsigned int|unsigned char|signed char|u32|s16|s32) ([a-z_][\w, ]*);$', re.M)
# split comma decls into separate lines inside the function
def norm(s):
    head, body = s[:body_start], s[body_start:]
    def rep(m):
        names = [n.strip() for n in m.group(3).split(',')]
        return '\n'.join('%s%s %s;' % (m.group(1), m.group(2), n) for n in names)
    return head + decl_re.sub(rep, body, count=0)
src = norm(src)
def decls(s):
    return [m for m in decl_re.finditer(s, body_start)]
def score(t):
    open('/tmp/ls_try.c', 'w').write(t)
    v = subprocess.run(['python3', 'tools/verify.py', '/tmp/ls_try.c', func, '-G8', '--asG', '0'] + extra,
                       capture_output=True, text=True).stdout
    if v.startswith('EXACT'): return 0
    mm = re.search(r'(\d+) words', v); return int(mm.group(1)) if mm else 9999
best = score(src); cur = src; print('base', best, flush=True)
for rnd in range(2):
    ds = decls(cur)
    for k in range(len(ds)):
        m = decls(cur)[k]
        for t in TYPES:
            if t == m.group(2): continue
            trial = cur[:m.start()] + '%s%s %s;' % (m.group(1), t, m.group(3)) + cur[m.end():]
            v = score(trial)
            if v < best:
                best, cur = v, trial; print('->', best, t, m.group(3), flush=True)
                m = decls(cur)[k]
                if best == 0: break
        if best == 0: break
    if best == 0: break
open(f + '.ls.c', 'w').write(cur); print('final', best)
