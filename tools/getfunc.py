#!/usr/bin/env python3
"""Set up a work folder for one function: scratch/FUNC/
  in.s      the function's assembly (no nonmatching/endlabel lines)
  m2c_in.s  same plus the jump tables it uses, in a .rodata section (input for m2c)
  m2c.c     m2c's first-draft C
  info.txt  size, jump tables (with addresses: use the first for verify.py --rodata), globals used

usage: getfunc.py FUNC
"""
import os, re, subprocess, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import match

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def main():
    fn = sys.argv[1]
    src = ''.join(open(p).read() for p in match.ASM)
    m = re.search(r'nonmatching %s, (0x[0-9A-F]+)\n(.*?)endlabel %s\n' % (fn, fn), src, re.S)
    if not m:
        sys.exit('not found: ' + fn)
    size, body = int(m.group(1), 16), m.group(2)
    d = os.path.join(ROOT, 'scratch', match.OVL and 'ovl_' + match.OVL or '', fn)
    os.makedirs(d, exist_ok=True)
    body = '\n'.join(l for l in body.split('\n') if not l.startswith('nonmatching'))
    open(os.path.join(d, 'in.s'), 'w').write(body + '\n')
    jt = sorted(set(re.findall(r'%lo\((jtbl_[0-9A-F]{8})\)', body)))
    import struct
    exe = open(match.EXE, 'rb').read()
    start = int(fn[5:], 16)
    ro = []
    for j in jt:
        a = int(j[5:], 16)
        words = []
        while True:
            w = struct.unpack_from('<I', exe, a - 0x80010000 + 0x800 + 4 * len(words))[0]
            if not (start <= w < start + size):
                break
            words.append(w)
        ro.append('dlabel %s\n' % j + ''.join('.word .L%08X\n' % w for w in words))
    # make sure every jump-table target has a label in the code
    targets = set(re.findall(r'\.word \.L([0-9A-F]{8})', ''.join(ro)))
    have = set(re.findall(r'^\s*\.L([0-9A-F]{8}):', body, re.M))
    lines = []
    for l in body.split('\n'):
        mm = re.match(r'\s*/\* [0-9A-F]+ ([0-9A-F]{8}) ', l)
        if mm and mm.group(1) in targets and mm.group(1) not in have:
            lines.append('  .L%s:' % mm.group(1))
            have.add(mm.group(1))
        lines.append(l)
    body2 = '\n'.join(lines)
    m2in = body2 + ('\n.section .rodata\n' + '\n'.join(ro) if ro else '')
    open(os.path.join(d, 'm2c_in.s'), 'w').write(m2in)
    r = subprocess.run([sys.executable, os.path.join(ROOT, 'tools', 'm2c', 'm2c.py'), '--target', 'mipsel-gcc-c',
                        '--valid-syntax', os.path.join(d, 'm2c_in.s')], capture_output=True, text=True)
    open(os.path.join(d, 'm2c.c'), 'w').write(r.stdout or ('/* m2c failed:\n%s */\n' % r.stderr))
    gp = sorted(set(re.findall(r'%gp_rel\((\w+)\)', body)))
    hi = sorted(set(re.findall(r'%hi\((\w+)\)', body)) - set(jt))
    calls = sorted(set(re.findall(r'jal\s+(\w+)', body)))
    info = ['%s: %d bytes (%d instructions)' % (fn, size, size // 4),
            'jump tables: ' + (', '.join(jt) or 'none') + ('   -> verify.py --rodata 0x%s' % jt[0][5:] if jt else ''),
            'via $gp (define these in the C file, i.e. module variables): ' + ', '.join(gp),
            'via lui (declare extern): ' + ', '.join(hi),
            'calls: ' + ', '.join(calls)]
    open(os.path.join(d, 'info.txt'), 'w').write('\n'.join(info) + '\n')
    print('\n'.join(info))
    print('m2c draft: %d lines%s' % (r.stdout.count('\n'), '' if r.stdout else ' (FAILED: %s)' % r.stderr.strip()[-200:]))


if __name__ == '__main__':
    main()
