#!/usr/bin/env python3
"""Copy a verified C file into src/matched/FUNC.c, swapping the autotry prelude for common.h.
Refuses if verify.py isn't EXACT or if m2c helper macros are still used.
usage: promote.py FILE.c FUNC [--rodata ADDR]"""
import os, re, subprocess, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from autotry import PRELUDE
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
src, fn = sys.argv[1], sys.argv[2]
extra = sys.argv[3:]
t = open(src).read()
pre = set(PRELUDE.split('\n')) - {''}
body = '\n'.join(l for l in t.split('\n') if l not in pre and l != '#include "common.h"').strip() + '\n'
if 'M2C_' in body:
    sys.exit('still uses M2C_ macros: rewrite as real C first')
uses = re.search(r'\b(u8|u16|u32|s8|s16|s32|MATRIX)\b', body)
ro = extra[extra.index('--rodata') + 1] if '--rodata' in extra else None
out = ('/* verify-rodata: %s */\n' % ro if ro and 'verify-rodata' not in body else '') + ('#include "common.h"\n' if uses else '') + body
dst = os.path.join(ROOT, 'src', 'matched', fn + '.c')
open(dst, 'w').write(out)
r = subprocess.run([sys.executable, os.path.join(ROOT, 'tools', 'verify.py'), dst, fn, '-G8', '--asG', '0'] + extra,
                   capture_output=True, text=True)
print(r.stdout.strip() or r.stderr.strip())
if not r.stdout.startswith('EXACT'):
    os.unlink(dst); sys.exit('not saved')
