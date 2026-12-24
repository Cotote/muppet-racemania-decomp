#!/usr/bin/env python3
"""Build the game's three program files from source and compare them with the originals.

  build/SLUS_012.37   src/matched/     + asm/main.s, asm/main2.s, asm/data/
  build/MEMORY.BIN    src/ovl_memory/  + asm/ovl_memory/
  build/FMV.BIN       src/ovl_fmv/     + asm/ovl_fmv/

usage: build.py [main] [memory] [fmv] [--clean]      (default: all three; only changed files are compiled again)

How it works
- Every C file is compiled and placed at the address in its function name. Its .rodata (jump tables, texts) goes to the
  address in its `verify-rodata:` comment.
- The assembly listings only supply what no C file supplies: Sony's library, the hand-written drawing code and the data. A
  function that has a C file is cut out of the listing, so its assembly is never used.
- A C function may get smaller than the original (the rest is filled with zeros) but not bigger: the build then stops and
  says which file is too big, and by how much.
"""
import bisect, glob, hashlib, os, re, shutil, subprocess, sys, types
from concurrent.futures import ThreadPoolExecutor

R = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
os.chdir(R)
sys.path.insert(0, 'tools')
os.environ.pop('MRM_OVL', None)
import match  # noqa: E402

GP = 0x800AFEC8
AS = ['mipsel-linux-gnu-as', '-EL', '-march=r3000', '-mtune=r3000', '-no-pad-sections', '-O1', '-G0', '-msoft-float', '-I', 'include', '-I', '.']
LIBC = {'memset': 0x80093340}       # calls the compiler makes by itself

PROGRAMS = {
    # original, output, start address, bytes before the start address, C folder, compiler -G, listings (name, first, end)
    'main': dict(orig='SLUS_012.37', out='SLUS_012.37', start=0x80010000, header=0x800, src='src/matched', G=8,
                 asm=['asm/main.s', 'asm/main2.s', 'asm/data/main_data.data.s'], raw=[(0x8001F94C, 0x80020150)]),
    'memory': dict(orig='overlays/memory.bin', out='MEMORY.BIN', start=0x800E3DD8, header=0, src='src/ovl_memory', G=0,
                   asm=['asm/ovl_memory/data/memory.rodata.s', 'asm/ovl_memory/memory.s',
                        'asm/ovl_memory/data/memory_data.data.s'], raw=[]),
    # the movie player's data is half a megabyte of tables: taken straight from the original file
    'fmv': dict(orig='overlays/fmv.bin', out='FMV.BIN', start=0x800E3DD8, header=0, src='src/ovl_fmv', G=0,
                asm=['asm/ovl_fmv/data/fmv.rodata.s', 'asm/ovl_fmv/fmv.s'], raw=[(0x800E7AF0, None)],
                # Sony's assembler filled the last word of each original source file's constants with leftover memory
                # instead of zeros (movie.c, Malloc.c, iso9660.c). It means nothing, but it is in the file.
                junk={0x800E3F89: (0x65, 0x32, 0x18), 0x800E3FE5: (0x69, 0x72, 0x2C), 0x800E45C5: (0x73, 0x73, 0x69)}),
}


def run(cmd):
    r = subprocess.run(cmd, capture_output=True, text=True)
    if r.returncode:
        sys.exit('\n'.join(['FAILED: ' + ' '.join(cmd[:1] + cmd[-3:])] + (r.stderr or r.stdout).strip().split('\n')[:20]))
    return r.stdout


def newest(paths):
    return max(os.path.getmtime(p) for p in paths)


def compile_c(job):
    """C file -> object. Returns the error text, or None."""
    f, o, G, common = job
    if os.path.exists(o) and os.path.getmtime(o) > max(os.path.getmtime(f), common):
        return None
    try:
        tmp, _, _ = match.build(f, types.SimpleNamespace(opt='-O2', G=G, cc='2.7.2', aspsx='2.56', extra='', asG=0))
    except SystemExit as e:
        return '%s: %s' % (f, e)
    s = os.path.join(tmp, 'link.s')
    open(s, 'w').write(match.external_data(open(os.path.join(tmp, 'out.s')).read()))
    r = subprocess.run(['mipsel-linux-gnu-as', '-EL', '-march=r3000', '-mtune=r3000', '-no-pad-sections', '-G0',
                        '-msoft-float', '-o', o, s], capture_output=True, text=True)
    shutil.rmtree(tmp, True)
    return '%s: %s' % (f, r.stderr) if r.returncode else None


def sections(o):
    return {n: int(s, 16) for n, s in re.findall(r'^\s*\d+ (\S+)\s+([0-9a-f]+)', run(['mipsel-linux-gnu-objdump', '-h', o]), re.M)}


def symbols(o):
    """[(name, type, value or None)]"""
    r = []
    for l in run(['mipsel-linux-gnu-nm', o]).split('\n'):
        p = l.split()
        if len(p) == 2: r.append((p[1], p[0], None))
        elif len(p) == 3: r.append((p[2], p[1], int(p[0], 16)))
    return r


def cut_listing(path, covered, folder):
    """Write the parts of a listing that no C file supplies. covered: sorted [(start, end)]. Returns [(address, end, .s file)]."""
    starts = [c[0] for c in covered]

    def cover(a):
        i = bisect.bisect_right(starts, a) - 1
        return covered[i] if i >= 0 and a < covered[i][1] else None
    lines = open(path).read().split('\n')
    addr = [None] * len(lines)
    for i, l in enumerate(lines):
        m = re.match(r'\s*/\* [0-9A-F]+ ([0-9A-F]{8})(?: [0-9A-F]+)? \*/', l)
        if m: addr[i] = int(m[1], 16)
    pieces, cur, start, pending, last = [], None, None, [], None
    for i, l in enumerate(lines):
        t = l.strip()
        if addr[i] is None:
            if re.match(r'(glabel|alabel|jlabel|dlabel|ehlabel|\.L\w+:|\w+:)', t): pending.append(l)
            continue        # "nonmatching", size and .align lines aren't needed: .org below keeps every address right
        c = cover(addr[i])
        if c:
            cur, pending = None, []
            continue
        if cur is None:
            cur, start = [], addr[i]
            pieces.append([start, None, cur])
        if last is not None and pending and any(p.strip().startswith(('dlabel', 'glabel')) for p in pending):
            cur.append('.org 0x%X' % (addr[i] - start))
        cur += pending + [l]
        pending = []
        last = addr[i]
        pieces[-1][1] = addr[i]
    out = []
    for a, b, body in pieces:
        s = '%s/%08X.s' % (folder, a)
        open(s, 'w').write('.include "macro.inc"\n.set noat\n.set noreorder\n.section .text, "ax"\n'
                           + re.sub(r'(?m)^(\s*)\bglabel (\w+)', r'\1.globl \2\n\2:', '\n'.join(body))
                           .replace('alabel ', 'jlabel ').replace('dlabel ', 'jlabel ') + '\n')
        out.append((a, b, s))
    return out


def build(name, main_syms):
    p = PROGRAMS[name]
    if not os.path.exists(p['orig']):
        sys.exit('%s is missing: run tools/extract_overlays.py on your disc image first' % p['orig'])
    orig = open(p['orig'], 'rb').read()
    end = p['start'] + len(orig) - p['header']
    d = 'build/' + name
    os.makedirs(d + '/c', exist_ok=True)
    shutil.rmtree(d + '/asm', True); os.makedirs(d + '/asm')

    # 1. compile
    src = sorted(glob.glob(p['src'] + '/*.c'))
    obj = {f: '%s/c/%s.o' % (d, os.path.basename(f)[:-2]) for f in src}
    for o in set(glob.glob(d + '/c/*.o')) - set(obj.values()):
        os.remove(o)
    common = newest(glob.glob('include/*.h') + ['tools/match.py', 'tools/build.py'])
    with ThreadPoolExecutor(os.cpu_count() or 2) as ex:
        errs = [e for e in ex.map(compile_c, [(f, obj[f], p['G'], common) for f in src]) if e]
    if errs:
        sys.exit('\n'.join(errs))

    # 2. where everything goes
    place = []          # (address, end, linker input)
    code = 0
    for f in src:
        o = obj[f]
        sec = sections(o)
        first = min((v, n) for n, t, v in symbols(o) if t in 'Tt' and re.match(r'func_[0-9A-F]{8}$', n))
        a = int(first[1][5:], 16) - first[0]
        place.append((a, a + sec['.text'], '%s(.text)' % o)); code += sec['.text']
        text = open(f).read()
        for s in ('rodata', 'sdata'):
            m = re.search(r'verify-%s: (0x[0-9A-Fa-f]+)' % s, text)
            if m:
                place.append((int(m[1], 16), int(m[1], 16) + sec['.' + s], '%s(.%s)' % (o, s)))
            elif s == 'rodata' and sec.get('.rodata'):
                sys.exit('%s has constants or texts but no "verify-rodata: ADDRESS" comment' % f)
    covered = sorted((a, b) for a, b, _ in place)
    pieces = [x for l in p['asm'] for x in cut_listing(l, covered, d + '/asm')]
    for a, b in p['raw']:
        s = '%s/asm/%08X.s' % (d, a)
        b = b or end
        open(s, 'w').write('.section .text, "ax"\n.incbin "%s", 0x%X, 0x%X\n' % (p['orig'], a - p['start'] + p['header'], b - a))
        pieces.append((a, b, s))
    for a, v in p.get('junk', {}).items():
        s = '%s/asm/%08X.s' % (d, a)
        open(s, 'w').write('.section .text, "ax"\n.byte %s\n' % ', '.join(map(str, v)))
        pieces.append((a, a + len(v), s))
    for a, b, s in pieces:
        run(AS + ['-o', s[:-2] + '.o', s])
        place.append((a, b, s[:-2] + '.o(.text)'))
    place.sort()
    for (a, b, i), (a2, _, i2) in zip(place, place[1:]):
        if b > a2:
            sys.exit('%s: too big by %d bytes, it runs into %s' % (i, b - a2, i2))
    if place[-1][1] > end:
        sys.exit('%s: runs past the end of the file' % place[-1][2])

    # 3. symbols nobody defines are variables outside the file, or addresses inside something: use the address in the name
    need, have = set(), set()
    for o in list(obj.values()) + [s[:-2] + '.o' for _, _, s in pieces]:
        for n, t, _ in symbols(o):
            (need if t in 'UC' else have).add(n)
    extra = []
    for n in sorted(need - have):
        m = re.match(r'(?:D|func|jtbl)_([0-9A-F]{8})$', n)
        if n in main_syms: v = main_syms[n]
        elif n in LIBC: v = LIBC[n]
        elif m: v = int(m[1], 16)
        else: sys.exit('nothing defines ' + n)
        extra.append('%s = 0x%08X;' % (n, v))
    ld = '%s/%s.ld' % (d, name)
    open(ld, 'w').write('/* made by tools/build.py */\nSECTIONS\n{\n    _gp = 0x%08X;\n    .prog 0x%08X : SUBALIGN(1)\n    {\n        FILL(0x00000000);\n'
                        % (GP, p['start'])
                        + ''.join('        . = 0x%X; %s;\n' % (a - p['start'], i) for a, _, i in place)
                        + '        . = 0x%X;\n    }\n    /DISCARD/ : { *(*); }\n}\n' % (end - p['start']) + '\n'.join(extra) + '\n')
    elf = '%s/%s.elf' % (d, name)
    run(['mipsel-linux-gnu-ld', '-nostdlib', '-T', ld, '-Map', elf[:-4] + '.map', '-o', elf])
    run(['mipsel-linux-gnu-objcopy', '-O', 'binary', elf, elf[:-4] + '.img'])
    out = 'build/' + p['out']
    head = b''
    if p['header']:
        run(AS + ['-o', d + '/asm/header.o', 'asm/header.s'])
        run(['mipsel-linux-gnu-objcopy', '-O', 'binary', '-j', '.data', d + '/asm/header.o', d + '/asm/header.bin'])
        head = open(d + '/asm/header.bin', 'rb').read().ljust(p['header'], b'\0')
    got = head + open(elf[:-4] + '.img', 'rb').read()
    open(out, 'wb').write(got)

    # 4. compare
    bad = [i for i in range(min(len(got), len(orig))) if got[i] != orig[i]]
    print('%-18s %3d C files, %6d bytes of code from C: ' % (out, len(src), code), end='')
    if got == orig:
        print('IDENTICAL to the original (sha1 %s)' % hashlib.sha1(got).hexdigest())
    else:
        print('DIFFERENT: %d bytes%s' % (len(bad), '' if len(got) == len(orig) else ', size %d instead of %d' % (len(got), len(orig))))
        seen = []
        for i in bad:
            a = i - p['header'] + p['start']
            w = [x for x in place if x[0] <= a]
            n = w[-1][2] if a >= p['start'] and w else 'header'
            if n not in seen:
                seen.append(n)
                if len(seen) <= 20: print('    first at %08X in %s' % (a, n))
    return {n: v for n, t, v in symbols(elf) if v is not None}, got == orig


def main():
    args = sys.argv[1:]
    if '--clean' in args:
        args.remove('--clean'); shutil.rmtree('build', True)
    which = args or list(PROGRAMS)
    if [a for a in which if a not in PROGRAMS]:
        sys.exit(__doc__)
    ok, syms = True, {}
    for n in PROGRAMS:
        if n in which:
            s, same = build(n, syms if n != 'main' else {})
            if n == 'main': syms = {k: v for k, v in s.items() if v < 0x800E3DD8}
            ok = ok and same
    sys.exit(0 if ok else 1)


main()
