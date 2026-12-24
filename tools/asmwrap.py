#!/usr/bin/env python3
"""asmwrap.py FUNC [COMMENT] > out.c
Turn a hand-written function from asm/main*.s into a C file holding it as a top-level __asm__ block
(".set\\tnoreorder" with a tab so maspsx leaves it alone; .ent/.end so it is a real function)."""
import re, sys, os
R = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
func = sys.argv[1]
note = sys.argv[2] if len(sys.argv) > 2 else 'hand-written assembly'
src = open(os.path.join(R, 'asm/main.s')).read() + open(os.path.join(R, 'asm/main2.s')).read()
m = re.search(r'^glabel %s\n(.*?)^endlabel %s' % (func, func), src, re.M | re.S)
out = []
for l in m.group(1).split('\n'):
    l = re.sub(r'/\*.*?\*/', '', l).strip()
    if not l:
        continue
    if l.startswith('glabel ') or l.startswith('alabel '):
        out.append('"%s:\\n"' % l.split()[1]); continue
    if l.endswith(':'):
        out.append('"%s\\n"' % l); continue
    out.append('    "    %s\\n"' % re.sub(r'\s+', ' ', l, count=1))
print('/* %s - %s. Not compiler output, so it is kept as assembly here,\n * byte-for-byte the original. */\n' % (func, note))
print('__asm__(')
print('    ".set\\tnoreorder\\n"\n    ".set\\tnoat\\n"\n    ".globl %s\\n"\n    ".type %s, @function\\n"\n    ".ent\\t%s\\n"' % (func, func, func))
print('"%s:\\n"' % func)
print('\n'.join(out))
print('    ".end\\t%s\\n"\n    ".size %s, . - %s\\n"\n    ".set\\tat\\n"\n    ".set\\treorder\\n"\n);' % (func, func, func))
