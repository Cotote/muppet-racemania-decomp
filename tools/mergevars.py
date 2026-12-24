#!/usr/bin/env python3
"""Try reusing one local variable for another (the original code often reuses a temp).

usage: mergevars.py FILE.c FUNC

For every pair of simple locals (a, b) declared at the top of FUNC, renames b to a inside FUNC,
drops b's declaration, compiles and reports any pair that raises the adiff score. A pair only makes
sense if the two lifetimes do not overlap, so check the semantics of anything it suggests by hand.
"""
import itertools, os, re, subprocess, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def score(text, func):
    tmp = '/tmp/mergevars_t.c'
    open(tmp, 'w').write(text)
    out = subprocess.run([sys.executable, os.path.join(ROOT, 'tools', 'adiff.py'), tmp, func, '-G', '8', '--asG', '0'],
                         capture_output=True, text=True).stdout.split('\n')[0]
    m = re.search(r'target (\d+), got (\d+), aligned-equal (\d+)', out)
    return -1 if not m else int(m.group(3)) * 2 - abs(int(m.group(1)) - int(m.group(2)))


def main():
    src, func = sys.argv[1], sys.argv[2]
    text = open(src).read()
    m = re.search(r'^[^\n]*\b%s\([^)]*\)\s*\{\n' % func, text, re.M)
    start = m.end()
    end = text.index('\n}\n', start) + 3
    body = text[start:end]
    decls = []
    for mm in re.finditer(r'^    ((?:unsigned |signed )?\w+) (\w+(?:, \w+)*);\n', body, re.M):
        for n in mm.group(2).split(', '):
            decls.append((mm.group(1), n))
    base = score(text, func)
    print('base', base, 'vars', [d[1] for d in decls], flush=True)
    for (ta, a), (tb, b) in itertools.permutations(decls, 2):
        if ta != tb:
            continue
        nb = body
        # drop b from its declaration line
        nb = re.sub(r'^(    %s )(.*)$' % re.escape(tb),
                    lambda q: q.group(1) + ', '.join(x for x in q.group(2).rstrip(';').split(', ') if x != b) + ';'
                    if b in q.group(2).rstrip(';').split(', ') else q.group(0), nb, count=0, flags=re.M)
        nb = re.sub(r'^    %s ;\n' % re.escape(tb), '', nb, flags=re.M)
        nb = re.sub(r'\b%s\b' % b, a, nb)
        sc = score(text[:start] + nb + text[end:], func)
        if sc > base:
            print('%d  %s -> %s' % (sc, b, a), flush=True)


if __name__ == '__main__':
    main()
