#!/usr/bin/env python3
"""inlinesearch.py FILE FUNC [--rodata ADDR]
For each simple statement `NAME = EXPR;` inside FUNC whose NAME is read exactly once before it is next
assigned (and nothing in EXPR is assigned in between), try replacing that read with (EXPR) and
deleting the statement. Greedy: keeps any change that raises the LCS score (adiff --lcs). Writes FILE.inl.c."""
import re, subprocess, sys
f, func = sys.argv[1], sys.argv[2]
extra = ['--rodata', sys.argv[sys.argv.index('--rodata') + 1]] if '--rodata' in sys.argv else []
def score(t):
    open('/tmp/inl_try.c', 'w').write(t)
    v = subprocess.run(['python3', 'tools/verify.py', '/tmp/inl_try.c', func, '-G8', '--asG', '0'] + extra,
                       capture_output=True, text=True).stdout
    if v.startswith('EXACT'): return 0
    a = subprocess.run(['python3', 'tools/adiff.py', '/tmp/inl_try.c', func, '-G8', '--asG', '0', '--lcs'],
                       capture_output=True, text=True).stdout
    m = re.search(r'LCS (\d+)', a); return 100000 - int(m.group(1)) if m else 999999
src = open(f).read()
best = score(src); print('base', best, flush=True)
def candidates(s):
    start = s.index(func + '(')
    body0 = s.index('{', start)
    lines = s.split('\n')
    off = s[:body0].count('\n')
    out = []
    for i in range(off, len(lines)):
        m = re.match(r'^(\s+)([A-Za-z_]\w*) = ([^;]+);\s*$', lines[i])
        if not m: continue
        name, expr = m.group(2), m.group(3)
        if re.search(r'\b%s\b' % name, expr): continue
        idents = set(re.findall(r'[A-Za-z_]\w*', expr))
        uses = []
        for j in range(i + 1, len(lines)):
            l = lines[j]
            if re.match(r'^\s*(%s)\s*=[^=]' % name, l) or re.search(r'\b%s\s*(\+\+|--|[-+*/|&^]=)' % name, l):
                ind = len(l) - len(l.lstrip())
                rhs = l.split('=', 1)[1] if '=' in l else name
                if ind > len(m.group(1)) or re.search(r'\b%s\b' % name, rhs) or not re.match(r'^\s*%s\s*=[^=]' % name, l):
                    uses = None   # conditional or self-referencing reassignment: the old value may live on
                break
            if re.search(r'\b(if|else)\b[^;]*\b%s\s*=[^=]' % name, l):
                uses = None; break
            am = re.match(r'^\s*(.*?[^=!<>+\-*/|&^])(=|\+=|-=|\*=|/=|\|=|&=|\^=)(?!=)', l)
            lhs = am.group(1) if am else ''
            if re.search(r'\+\+|--', l) or (lhs and set(re.findall(r'[A-Za-z_]\w*', lhs)) & idents) or '(' in lhs:
                if lhs and re.match(r'^\s*%s\s*$' % name, lhs):
                    pass
                else:
                    if set(re.findall(r'[A-Za-z_]\w*', l)) & idents or re.search(r'\b%s\b' % name, l) or '(' in lhs:
                        uses = None; break
            if re.search(r'\bfunc_[0-9A-F]{8}\s*\(', l) and re.search(r'D_|->|\[|\*\s*\w', expr) and not re.search(r'\b%s\b' % name, l):
                uses = None; break
            uses += [j] * len(re.findall(r'\b%s\b' % name, l))
            if l.strip().startswith('}') and l.strip() == '}' and lines[j][:1] == '}': break
            if re.match(r'^\s*(for|while|do)\b', l) or 'goto' in l or re.match(r'^\s*\w+:', l): uses = None; break
        if uses and len(uses) == 1:
            out.append((i, uses[0], name, expr))
    return out
improved = True
while improved and best:
    improved = False
    for (i, j, name, expr) in candidates(src):
        lines = src.split('\n')
        lines[j] = re.sub(r'\b%s\b' % name, '(' + expr + ')', lines[j], count=1)
        del lines[i]
        t = '\n'.join(lines)
        sc = score(t)
        if sc < best:
            best, src = sc, t; improved = True
            print(best, 'inlined', name, '=', expr, flush=True)
            break
open(f + '.inl.c', 'w').write(src); print('final', best)
