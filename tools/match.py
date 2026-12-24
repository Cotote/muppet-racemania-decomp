#!/usr/bin/env python3
"""Compile one C file with the old PS1 toolchain and compare a function in it against the original game.

usage: match.py FILE.c FUNC [--cc 2.7.2] [-G 8] [--aspsx 2.56] [--opt -O2] [--extra "..."] [-v]

Instructions are compared with their address fields masked wherever the compiled object has a
relocation (symbol addresses aren't known until link time); everything else must be identical.
"""
import argparse, os, re, struct, subprocess, sys, tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
EXE = os.path.join(ROOT, 'SLUS_012.37')
ASM = [os.path.join(ROOT, 'asm', f) for f in ('main.s', 'main2.s')]
# MRM_OVL=memory|fmv: work on one of the two code files the game loads from the disc (BITS/MEMORY.BIN, FMV/FMV.BIN).
# The image is the main program with that file placed behind it at its load address 0x800E3DD8, so addresses work as usual.
OVL = os.environ.get('MRM_OVL', '')
if OVL:
    ASM = [os.path.join(ROOT, 'asm', 'ovl_' + OVL, OVL + '.s')]
    IMG = os.path.join(ROOT, 'scratch', 'ovl_%s.img' % OVL)
    if not os.path.exists(IMG):
        _m = open(EXE, 'rb').read(); _d = open(os.path.join(ROOT, 'overlays', OVL + '.bin'), 'rb').read()
        os.makedirs(os.path.dirname(IMG), exist_ok=True)
        open(IMG, 'wb').write(_m + b'\0' * (0x800 + 0x800E3DD8 - 0x80010000 - len(_m)) + _d)
    EXE = IMG
MASPSX = os.path.join(ROOT, 'tools', 'maspsx', 'maspsx.py')


def func_size(name):
    for p in ASM:
        m = re.search(r'^nonmatching %s, 0x([0-9A-F]+)' % name, open(p).read(), re.M)
        if m:
            return int(m.group(1), 16)
    sys.exit('no size known for ' + name)


def target_words(name, size=None):
    addr = int(name.split('_')[1], 16)
    size = size or func_size(name)
    d = open(EXE, 'rb').read()
    off = addr - 0x80010000 + 0x800
    return list(struct.unpack('<%dI' % (size // 4), d[off:off + size]))


def external_data(s):
    """Drop the variables a C file defines (named D_ADDRESS) from its assembly. They then become external, and the ones
    in the data listing, which hold the real starting values at the real addresses, are used."""
    out = []
    for line in s.split('\n'):
        t = line.strip()
        if re.match(r'(D_[0-9A-F]{8}):$', t) or re.match(r'\.globl\s+D_[0-9A-F]{8}$', t):
            continue
        if re.match(r'\.(byte|half|word|space)\b', t) and out and out[-1].strip() in ('.section .sdata', '.section .sbss', '.align\t2', '.align 2', '\t.align 2'):
            continue
        out.append(line)
    return '\n'.join(out)


def build(cfile, a):
    tmp = tempfile.mkdtemp()
    import atexit, shutil
    atexit.register(shutil.rmtree, tmp, True)   # don't leak a temp dir per compile
    pre = subprocess.run(['cpp', '-P', '-undef', '-nostdinc', '-D__GNUC__=2', '-Dmips', '-D__mips__',
                          '-I', os.path.join(ROOT, 'include'), cfile], capture_output=True, text=True)
    if pre.returncode:
        sys.exit(pre.stderr)
    cc1 = os.path.join(ROOT, 'tools', 'gcc', a.cc, 'cc1')
    flags = [a.opt, '-G%d' % a.G, '-mips1', '-mcpu=3000', '-fgnu-linker', '-mno-abicalls'] + ([] if os.environ.get('NOGPOPT') else ['-mgpopt']) + [
             '-msoft-float', '-quiet'] + a.extra.split()
    cc = subprocess.run([cc1] + flags, input=pre.stdout, capture_output=True, text=True)
    if cc.returncode or not cc.stdout.strip():
        sys.exit('compile failed:\n' + cc.stderr)
    s_path = os.path.join(tmp, 'out.s')
    open(os.path.join(tmp, 'cc1.s'), 'w').write(cc.stdout)
    mas = subprocess.run([sys.executable, MASPSX, '-G%d' % a.G, '--aspsx-version', a.aspsx, '--expand-div'],
                         input=cc.stdout, capture_output=True, text=True)
    if mas.returncode:
        sys.exit('maspsx failed:\n' + mas.stderr)
    open(s_path, 'w').write(mas.stdout)
    o_path = os.path.join(tmp, 'out.o')
    asr = subprocess.run(['mipsel-linux-gnu-as', '-EL', '-march=r3000', '-mtune=r3000', '-no-pad-sections',
                          '-G%d' % a.asG, '-msoft-float', '-o', o_path, s_path], capture_output=True, text=True)
    if asr.returncode:
        sys.exit('assemble failed:\n' + asr.stderr)
    return tmp, o_path, cc.stdout


def obj_func(o_path, name, want_size=None):
    """Return (words, {word_index: reloc_type}) for FUNC in the object.
    want_size: if the target's listed size is bigger (hidden helpers after FUNC), take that many bytes."""
    syms = subprocess.run(['mipsel-linux-gnu-nm', '-S', '--defined-only', o_path], capture_output=True, text=True).stdout
    m = re.search(r'^([0-9a-f]+) ([0-9a-f]+) T %s$' % name, syms, re.M)
    if not m:
        m2 = re.search(r'^([0-9a-f]+) [Tt] %s$' % name, syms, re.M)
        if not m2:
            sys.exit('function %s not found in object' % name)
        start, size = int(m2.group(1), 16), None
    else:
        start, size = int(m.group(1), 16), int(m.group(2), 16)
    subprocess.run(['mipsel-linux-gnu-objcopy', '-O', 'binary', '-j', '.text', o_path, o_path + '.bin'], check=True)
    text = open(o_path + '.bin', 'rb').read()
    if size is None:
        size = len(text) - start
    if want_size and want_size > size:
        size = min(want_size, len(text) - start)
    words = list(struct.unpack('<%dI' % (size // 4), text[start:start + size]))
    rel = subprocess.run(['mipsel-linux-gnu-objdump', '-r', '-j', '.text', o_path], capture_output=True, text=True).stdout
    relocs = {}
    for off, typ in re.findall(r'^([0-9a-f]{8}) (R_MIPS_\w+)', rel, re.M):
        off = int(off, 16)
        if start <= off < start + size:
            relocs[(off - start) // 4] = typ
    return words, relocs


def dis_many(words):
    """Disassemble a list of words with one objdump call."""
    with tempfile.NamedTemporaryFile(suffix='.bin', delete=False) as f:
        f.write(struct.pack('<%dI' % len(words), *words))
    out = subprocess.run(['mipsel-linux-gnu-objdump', '-D', '-b', 'binary', '-m', 'mips:3000', '-EL',
                          '-M', 'reg-names=numeric', f.name], capture_output=True, text=True).stdout
    os.unlink(f.name)
    res = {}
    for m in re.finditer(r'^\s+([0-9a-f]+):\s+[0-9a-f]{8}\s+(.*)$', out, re.M):
        res[int(m.group(1), 16) // 4] = m.group(2).strip()
    return [res.get(i, '%08x' % w) for i, w in enumerate(words)]


def dis(word):
    b = struct.pack('<I', word)
    with tempfile.NamedTemporaryFile(suffix='.bin', delete=False) as f:
        f.write(b)
    out = subprocess.run(['mipsel-linux-gnu-objdump', '-D', '-b', 'binary', '-m', 'mips:3000', '-EL',
                          '-M', 'reg-names=numeric', f.name], capture_output=True, text=True).stdout
    os.unlink(f.name)
    m = re.search(r'^\s+0:\s+[0-9a-f]{8}\s+(.*)$', out, re.M)
    return m.group(1).strip() if m else '%08x' % word


def mask(word, typ):
    if typ == 'R_MIPS_26':
        return word & 0xFC000000
    if typ in ('R_MIPS_HI16', 'R_MIPS_LO16', 'R_MIPS_GPREL16'):
        return word & 0xFFFF0000
    return word


def is_branch(w):
    op = w >> 26
    return op in (1, 4, 5, 6, 7)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('cfile'); ap.add_argument('func')
    ap.add_argument('--cc', default='2.7.2'); ap.add_argument('-G', type=int, default=8)
    ap.add_argument('--aspsx', default='2.56'); ap.add_argument('--opt', default='-O2')
    ap.add_argument('--extra', default=''); ap.add_argument('-v', action='store_true')
    ap.add_argument('--asG', type=int, default=None, help='-G for GNU as (defaults to -G)')
    ap.add_argument('--size', type=lambda x: int(x, 0), default=None, help='override function size in bytes')
    ap.add_argument('-s', action='store_true', help='also print the compiled code with symbol names')
    a = ap.parse_args()
    if a.asG is None:
        a.asG = a.G
    tgt = target_words(a.func, a.size)
    tmp, o_path, cc_out = build(a.cfile, a)
    got, relocs = obj_func(o_path, a.func)
    n = max(len(tgt), len(got))
    bad = 0
    lines = []
    for i in range(n):
        t = tgt[i] if i < len(tgt) else None
        g = got[i] if i < len(got) else None
        ok = t is not None and g is not None and (mask(t, relocs.get(i)) == mask(g, relocs.get(i)))
        # branch offsets are local and must match exactly, which the unmasked compare already checks
        if not ok:
            bad += 1
        lines.append((ok, i, t, g))
    if bad == 0:
        print('MATCH %s (%d instructions)' % (a.func, len(tgt)))
    else:
        print('DIFF %s: %d of %d instructions differ (target %d, got %d)' % (a.func, bad, n, len(tgt), len(got)))
    if a.v or bad:
        DT, DG = dis_many(tgt), dis_many(got)
        print('    off  %-36s %s' % ('target', 'compiled'))
        print('\n'.join('%s %3x  %-36s %s' % (' ' if ok else '*', i * 4, DT[i] if t is not None else '-',
                                               DG[i] if g is not None else '-') for ok, i, t, g in lines))
    if a.s:
        print(subprocess.run(['mipsel-linux-gnu-objdump', '-dr', '-M', 'reg-names=numeric', o_path],
                             capture_output=True, text=True).stdout)
    sys.exit(0 if bad == 0 else 1)


if __name__ == '__main__':
    main()
