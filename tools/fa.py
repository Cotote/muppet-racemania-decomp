#!/usr/bin/env python3
"""Try source variants quickly.

usage: fa.py FILE.c FUNC OLD NEW [OLD NEW ...]

Each OLD/NEW pair is one variant, applied to FILE on its own; prints the adiff score of each.
A pair can change several places at once: split OLD and NEW with '@@' into the same number of parts.
"""
import os, subprocess, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def score(path, func):
    return subprocess.run([sys.executable, os.path.join(ROOT, 'tools', 'adiff.py'), path, func, '-G', '8', '--asG', '0'],
                          capture_output=True, text=True).stdout.split('\n')[0]


def main():
    src, func = sys.argv[1], sys.argv[2]
    text = open(src).read()
    pairs = sys.argv[3:]
    print('base', score(src, func), flush=True)
    for k in range(0, len(pairs) - 1, 2):
        olds, news = pairs[k].split('@@'), pairs[k + 1].split('@@')
        if len(olds) != len(news):
            print('variant %d: part counts differ' % (k // 2)); continue
        t = text
        ok = True
        for o, n in zip(olds, news):
            if o not in t:
                print('variant %d: not found: %r' % (k // 2, o[:60])); ok = False; break
            t = t.replace(o, n, 1)
        if not ok:
            continue
        out = '/tmp/fa_%d.c' % (k // 2)
        open(out, 'w').write(t)
        print('variant %d (%s):' % (k // 2, out), score(out, func), flush=True)


if __name__ == '__main__':
    main()
