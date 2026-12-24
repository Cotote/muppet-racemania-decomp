#!/usr/bin/env python3
"""Greedy type sweep: try other integer types for each local variable of FUNC and keep any change that
raises the adiff score. Writes the best version to FILE.best.c.

usage: typesweep.py FILE.c FUNC [--rounds N]

Only simple declarations at the top of the function are touched ("    short a, b;" lines, no initialisers).
"""
import re, subprocess, sys, os

TYPES = ['int', 'short', 'u16', 'u8', 's8', 'u32']
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def score(text, func):
    tmp = '/tmp/typesweep_t.c'
    open(tmp, 'w').write(text)
    out = subprocess.run([sys.executable, os.path.join(ROOT, 'tools', 'adiff.py'), tmp, func, '-G', '8', '--asG', '0'],
                         capture_output=True, text=True).stdout.split('\n')[0]
    m = re.search(r'target (\d+), got (\d+), aligned-equal (\d+)', out)
    if not m:
        return -1
    t, g, e = map(int, m.groups())
    return e * 2 - abs(t - g)


def split_decls(text, func):
    m = re.search(r'^[^\n]*\b%s\([^)]*\)\s*\{\n' % func, text, re.M)
    start = m.end()
    lines = []
    pos = start
    simple = re.compile(r'    (int|short|u16|u8|s8|u32|unsigned short|unsigned int|signed char|char|unsigned char) '
                        r'([A-Za-z_]\w*(?:, [A-Za-z_]\w*)*);\n')
    other = re.compile(r'    [A-Za-z_][^=(;{}]*;\n')     # any other declaration: skip over it
    while pos < len(text):
        mm = simple.match(text, pos)
        if mm:
            lines.append(mm)
            pos = mm.end()
            continue
        mo = other.match(text, pos)
        if not mo or mo.group(0).split()[0] in ('return', 'goto', 'break', 'continue'):
            break
        pos = mo.end()
    return lines


def main():
    src, func = sys.argv[1], sys.argv[2]
    rounds = int(sys.argv[sys.argv.index('--rounds') + 1]) if '--rounds' in sys.argv else 2
    text = open(src).read()
    # normalise "T a, b;" into one declaration per line so each can change on its own
    for mm in reversed(split_decls(text, func)):
        names = mm.group(2).split(', ')
        if len(names) > 1:
            text = text[:mm.start()] + ''.join('    %s %s;\n' % (mm.group(1), n) for n in names) + text[mm.end():]
    best = score(text, func)
    print('base', best, flush=True)
    for _ in range(rounds):
        improved = False
        for mm in split_decls(text, func):
            name = mm.group(2)
            for t in TYPES:
                if t == mm.group(1):
                    continue
                cand = text[:mm.start()] + '    %s %s;\n' % (t, name) + text[mm.end():]
                sc = score(cand, func)
                if sc > best:
                    best, text, improved = sc, cand, True
                    print('%d  %s -> %s' % (sc, name, t), flush=True)
                    break
        if not improved:
            break
    open(src + '.best.c', 'w').write(text)
    print('best', best, '->', src + '.best.c')


if __name__ == '__main__':
    main()
