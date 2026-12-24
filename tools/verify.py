#!/usr/bin/env python3
"""Strict check: link a compiled function at its real address, with every symbol at its real address
(taken from its D_/func_ name), and compare every byte with the original game file.

usage: verify.py FILE.c FUNC -G8 --asG 0 [--size N] [--rodata ADDR]

--rodata ADDR: place the object's .rodata (jump tables, constants) at ADDR (the original's first
jtbl_/D_ rodata address used by this function) and also check those bytes against the game.
--sdata ADDR: same for the object's .sdata when it holds GCC's own constant pool ($LCn bytes).
"""
import argparse, os, re, struct, subprocess, sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import match  # noqa: E402

GP = 0x800AFEC8


LIBC = {'memset': '80093340'}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('cfile'); ap.add_argument('func')
    ap.add_argument('-G', type=int, default=8); ap.add_argument('--size', type=lambda x: int(x, 0), default=None)
    ap.add_argument('--cc', default='2.7.2'); ap.add_argument('--aspsx', default='2.56')
    ap.add_argument('--opt', default='-O2'); ap.add_argument('--extra', default='')
    ap.add_argument('--asG', type=int, default=None)
    ap.add_argument('--rodata', type=lambda x: int(x, 0), default=None)
    ap.add_argument('--sdata', type=lambda x: int(x, 0), default=None)
    a = ap.parse_args()
    if a.asG is None:
        a.asG = a.G
    tmp, o_path, _ = match.build(a.cfile, a)
    # Variables this C file defines (its own module state) must sit at their real addresses for the
    # byte check: drop their definitions from the assembly so they become external, then re-assemble.
    s_path = os.path.join(tmp, 'out.s')
    s = match.external_data(open(s_path).read())
    open(s_path, 'w').write(s)
    r = subprocess.run(['mipsel-linux-gnu-as', '-EL', '-march=r3000', '-mtune=r3000', '-no-pad-sections',
                        '-G%d' % a.asG, '-msoft-float', '-o', o_path, s_path], capture_output=True, text=True)
    if r.returncode:
        sys.exit('re-assemble failed:\n' + r.stderr)
    addr = int(a.func.split('_')[1], 16)
    # every undefined symbol is named after its address
    und = subprocess.run(['mipsel-linux-gnu-nm', '-u', o_path], capture_output=True, text=True).stdout.split()
    und = [u for u in und if u != 'U']
    defsyms = []
    for u in und:
        m = re.match(r'(?:D|func|jtbl)_([0-9A-F]{8})$', u)
        if not m and u in LIBC:   # calls the compiler makes by itself (e.g. `char buf[40] = "";`)
            defsyms += ['--defsym', '%s=0x%s' % (u, LIBC[u])]
            continue
        if not m:
            sys.exit('cannot place symbol %s' % u)
        defsyms += ['--defsym', '%s=0x%s' % (u, m.group(1))]
    # place the function itself at its address (it may not be first in .text)
    syms = subprocess.run(['mipsel-linux-gnu-nm', o_path], capture_output=True, text=True).stdout
    off = int(re.search(r'^([0-9a-f]+) [Tt] %s$' % a.func, syms, re.M).group(1), 16)
    elf = os.path.join(tmp, 'out.elf')
    ld_script = os.path.join(tmp, 'v.ld')
    ro = '  .rodata 0x%X : SUBALIGN(4) { *(.rodata) }\n' % a.rodata if a.rodata else ''
    if a.sdata:
        ro += '  .sdata 0x%X : SUBALIGN(1) { *(.sdata) }\n' % a.sdata
    open(ld_script, 'w').write('SECTIONS {\n  .text 0x%X : SUBALIGN(4) { *(.text) }\n%s  /DISCARD/ : { *(.reginfo) *(.mdebug*) *(.pdr) *(.comment) *(.gnu.attributes) }\n}\n_gp = 0x%X;\n' % (addr - off, ro, GP))
    r = subprocess.run(['mipsel-linux-gnu-ld', '-nostdlib', '-T', ld_script, '-e', a.func, '-o', elf, o_path] + defsyms,
                       capture_output=True, text=True)
    if r.returncode:
        sys.exit('link failed:\n' + r.stderr)
    subprocess.run(['mipsel-linux-gnu-objcopy', '-O', 'binary', '-j', '.text', elf, elf + '.bin'], check=True)
    got = open(elf + '.bin', 'rb').read()
    size = a.size or match.func_size(a.func)
    got = got[off:off + size]
    exe = open(match.EXE, 'rb').read()
    tgt = exe[addr - 0x80010000 + 0x800:][:size]
    if got == tgt and a.sdata:
        subprocess.run(['mipsel-linux-gnu-objcopy', '-O', 'binary', '-j', '.sdata', elf, elf + '.sd'], check=True)
        sd = open(elf + '.sd', 'rb').read()
        if not sd or sd != exe[a.sdata - 0x80010000 + 0x800:][:len(sd)]:
            print('NOT EXACT %s: code identical, but .sdata (%d bytes at 0x%08X) differs' % (a.func, len(sd), a.sdata))
            return 1
        print('EXACT %s: all %d bytes identical at 0x%08X, plus %d bytes of sdata at 0x%08X' % (a.func, size, addr, len(sd), a.sdata))
        return 0
    if got == tgt and a.rodata:
        subprocess.run(['mipsel-linux-gnu-objcopy', '-O', 'binary', '-j', '.rodata', elf, elf + '.ro'], check=True)
        ro = open(elf + '.ro', 'rb').read()
        tro = exe[a.rodata - 0x80010000 + 0x800:][:len(ro)]
        if ro != tro:
            print('NOT EXACT %s: code identical, but .rodata (%d bytes at 0x%08X) differs' % (a.func, len(ro), a.rodata))
            return 1
        print('EXACT %s: all %d bytes identical at 0x%08X, plus %d bytes of rodata at 0x%08X' % (a.func, size, addr, len(ro), a.rodata))
        return 0
    if got == tgt:
        print('EXACT %s: all %d bytes identical at 0x%08X' % (a.func, size, addr))
        return 0
    bad = [i for i in range(0, size, 4) if got[i:i + 4] != tgt[i:i + 4]]
    print('NOT EXACT %s: %d words differ, first at +0x%X (got %08x want %08x)' % (
        a.func, len(bad), bad[0], struct.unpack_from('<I', got.ljust(size, b'\0'), bad[0])[0], struct.unpack_from('<I', tgt, bad[0])[0]))
    return 1


if __name__ == '__main__':
    sys.exit(main())
