#!/usr/bin/env python3
"""Search over the declaration order of scalar locals (register allocation depends on it).

The C file must contain a block between the lines `/* DECLS-BEGIN */` and `/* DECLS-END */`
with one `type name;` per line. Tries swaps / moves, keeps the best score, writes FILE.best.c.

usage: declsearch.py FILE.c FUNC [--iters N] [match options...]
"""
import os, random, re, subprocess, sys, tempfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import adiff, match  # noqa: E402
import difflib


def score(src, a, tgtT):
    with tempfile.NamedTemporaryFile('w', suffix='.c', delete=False, dir=os.path.dirname(os.path.abspath(a.cfile))) as f:
        f.write(src)
        path = f.name
    try:
        tmp, o_path, _ = match.build(path, a)
        got, _ = match.obj_func(o_path, a.func)
    except SystemExit:
        return -1, None
    finally:
        os.unlink(path)
    tw = SCORE_TGT
    relocs = match.obj_func(o_path, a.func)[1]
    same = sum(1 for i in range(min(len(tw), len(got))) if match.mask(tw[i], relocs.get(i)) == match.mask(got[i], relocs.get(i)))
    return same - abs(len(got) - len(tw)), len(got)


def main():
    import argparse
    ap = argparse.ArgumentParser()
    ap.add_argument('cfile'); ap.add_argument('func')
    ap.add_argument('--iters', type=int, default=300)
    ap.add_argument('-G', type=int, default=8); ap.add_argument('--asG', type=int, default=0)
    ap.add_argument('--cc', default='2.7.2'); ap.add_argument('--aspsx', default='2.56')
    ap.add_argument('--opt', default='-O2'); ap.add_argument('--extra', default='')
    ap.add_argument('--seed', type=int, default=1)
    a = ap.parse_args()
    random.seed(a.seed)
    src = open(a.cfile).read()
    m = re.search(r'(/\* DECLS-BEGIN \*/\n)(.*?)(\n\s*/\* DECLS-END \*/)', src, re.S)
    head, body, tail = src[:m.start(2)], m.group(2), src[m.end(2):]
    lines = [l for l in body.split('\n') if l.strip()]
    global SCORE_TGT
    SCORE_TGT = match.target_words(a.func)
    tgtT = None
    best = list(lines)
    bs, n = score(head + '\n'.join(best) + tail, a, tgtT)
    print('start', bs, n, flush=True)
    for it in range(a.iters):
        cand = list(best)
        r = random.random()
        i, j = random.sample(range(len(cand)), 2)
        if r < 0.5:
            cand[i], cand[j] = cand[j], cand[i]
        else:
            x = cand.pop(i); cand.insert(j, x)
        s, n = score(head + '\n'.join(cand) + tail, a, tgtT)
        if s > bs:
            bs, best = s, cand
            print('it %d: %d (len %s)' % (it, bs, n), flush=True)
    open(a.cfile.replace('.c', '.best.c'), 'w').write(head + '\n'.join(best) + tail)
    print('best', bs)
    print('\n'.join(best))


if __name__ == '__main__':
    main()
