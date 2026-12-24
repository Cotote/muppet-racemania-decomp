#!/usr/bin/env python3
"""Aligned diff: compile FILE.c, then line up its instructions against the original with a sequence
matcher (on mnemonic + registers), so insertions/deletions don't make everything after them 'differ'.

usage: adiff.py FILE.c FUNC [-G8] [--context N] [--all]
"""
import argparse, difflib, os, re, struct, subprocess, sys, tempfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import match  # noqa: E402


def disasm(words):
    with tempfile.NamedTemporaryFile(suffix='.bin', delete=False) as f:
        f.write(struct.pack('<%dI' % len(words), *words))
    out = subprocess.run(['mipsel-linux-gnu-objdump', '-D', '-b', 'binary', '-m', 'mips:3000', '-EL',
                          '-M', 'no-aliases,reg-names=numeric', f.name], capture_output=True, text=True).stdout
    os.unlink(f.name)
    res = {}
    for m in re.finditer(r'^\s+([0-9a-f]+):\s+[0-9a-f]{8}\s+(.*)$', out, re.M):
        res[int(m.group(1), 16) // 4] = m.group(2).strip().replace('\t', ' ')
    return [res.get(i, '?') for i in range(len(words))]


STRICT = False
OPS = False


def key(s):
    op = s.split(' ')[0]
    if OPS:
        return op
    regs = re.findall(r'\$\d+', s)
    return op + ' ' + ','.join(regs)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('cfile'); ap.add_argument('func')
    ap.add_argument('-G', type=int, default=8); ap.add_argument('--cc', default='2.7.2')
    ap.add_argument('--aspsx', default='2.56'); ap.add_argument('--opt', default='-O2')
    ap.add_argument('--extra', default=''); ap.add_argument('--context', type=int, default=2)
    ap.add_argument('--all', action='store_true'); ap.add_argument('--size', type=lambda x: int(x, 0), default=None)
    ap.add_argument('--asG', type=int, default=None)
    ap.add_argument('--lcs', action='store_true', help='also print the true LCS length (difflib can misalign long functions)')
    ap.add_argument('--ops', action='store_true', help='compare mnemonics only (ignore registers): structure check')
    ap.add_argument('--strict', action='store_true', help='compare immediates/offsets too (except relocated ones)')
    a = ap.parse_args()
    global STRICT, OPS
    STRICT = a.strict
    OPS = a.ops
    if a.asG is None:
        a.asG = a.G
    tgt = match.target_words(a.func, a.size)
    tmp, o_path, _ = match.build(a.cfile, a)
    got, relocs = match.obj_func(o_path, a.func, len(tgt) * 4)
    T, G = disasm(tgt), disasm(got)
    for i, t in relocs.items():
        if i < len(G):
            G[i] += '   <%s>' % t
    sm = difflib.SequenceMatcher(None, [key(x) for x in T], [key(x) for x in G], autojunk=False)
    same = sum(bl.size for bl in sm.get_matching_blocks())
    if STRICT:
        se = 0
        for bl in sm.get_matching_blocks():
            for k in range(bl.size):
                t, g = T[bl.a + k], G[bl.b + k]
                if '<R_' in g or t == g or re.match(r'^(j|jal|b\w*) ', t):
                    se += 1
        same = se
    print('%s: target %d, got %d, aligned-equal %d (%.1f%%)' % (a.func, len(T), len(G), same, 100.0 * same / len(T)))
    if a.lcs:
        A = [key(x) for x in T]; B = [key(x) for x in G]
        prev = [0] * (len(B) + 1)
        for x in A:
            cur = [0]
            for j, y in enumerate(B):
                cur.append(prev[j] + 1 if x == y else (cur[j] if cur[j] > prev[j + 1] else prev[j + 1]))
            prev = cur
        print('LCS %d (%.1f%%)' % (prev[-1], 100.0 * prev[-1] / len(T)))
    for tag, i1, i2, j1, j2 in sm.get_opcodes():
        if tag == 'equal':
            if a.all:
                for k in range(i2 - i1):
                    print('  %4x  %-40s %s' % ((i1 + k) * 4, T[i1 + k], G[j1 + k]))
            continue
        lo = max(0, i1 - a.context)
        for k in range(lo, i1):
            print('  %4x  %-40s %s' % (k * 4, T[k], G[j1 - (i1 - k)] if j1 - (i1 - k) >= 0 else ''))
        n = max(i2 - i1, j2 - j1)
        for k in range(n):
            t = T[i1 + k] if i1 + k < i2 else ''
            g = G[j1 + k] if j1 + k < j2 else ''
            print('%s %4x  %-40s %s' % ({'replace': '*', 'delete': '-', 'insert': '+'}[tag],
                                        (i1 + k) * 4 if i1 + k < i2 else i2 * 4, t, g))
        print('  ----')


if __name__ == '__main__':
    main()
