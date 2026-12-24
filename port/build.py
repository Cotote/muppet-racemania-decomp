#!/usr/bin/env python3
"""Builds the PC version from the game's C code.

  port/build.py            the Windows program, port/out/MuppetRaceMania.exe
  port/build.py test       a version without a screen for this Linux machine, port/out/mrm_test

How it fits together: the game's C is compiled for a 32-bit PC. Every variable keeps its PS1 address (see src/mem.c), so
variables the C files define are dropped and turned into plain addresses. Sony's routines are replaced by the ones marked PSX(...)
in port/src and port/draw."""
import concurrent.futures as cf, glob, hashlib, os, re, subprocess, sys
PORT = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.dirname(PORT)
sys.path.insert(0, PORT)
from patches import PATCHES, SKIP
sys.path.insert(0, os.path.join(ROOT, 'tools'))
TEST = 'test' in sys.argv; WIN = not TEST
OUT = os.path.join(PORT, 'out'); OBJ = os.path.join(OUT, 'test' if TEST else 'win'); os.makedirs(OBJ, exist_ok=True)
CC = 'i686-w64-mingw32-gcc' if WIN else 'gcc'
NM = 'i686-w64-mingw32-nm' if WIN else 'nm'
U = '_' if WIN else ''
OPT = ['-O2'] if not os.environ.get('O') else [os.environ['O']]
GAME = ['-m32', '-std=gnu89', '-w', '-g'] + OPT + ['-fcommon', '-fgnu89-inline', '-fno-builtin', '-fno-strict-aliasing', '-fwrapv', '-fno-delete-null-pointer-checks',
        '-fno-aggressive-loop-optimizations', '-ftrivial-auto-var-init=zero', '-msse2', '-mfpmath=sse', '-malign-double', '-fno-pic', '-fno-asynchronous-unwind-tables', '-fno-omit-frame-pointer', '-I' + ROOT + '/include'] + (['-mstackrealign'] if WIN else [])
HOST = ['-m32', '-std=gnu11', '-g', '-Wall', '-Wno-parentheses', '-Wno-misleading-indentation', '-Wno-pointer-to-int-cast', '-Wno-int-to-pointer-cast', '-Wno-array-bounds', '-Wno-stringop-overread', '-Wno-stringop-overflow', '-Wno-builtin-declaration-mismatch', '-O2', '-fno-strict-aliasing', '-fwrapv', '-msse2', '-mfpmath=sse', '-fno-pic', '-fno-omit-frame-pointer', '-I' + ROOT + '/include', '-I' + PORT + '/src', '-I' + PORT + '/chdr/include'] + (['-DTESTS'] if TEST else ['-mstackrealign'])
SDL = os.path.join(PORT, 'sdl', 'i686-w64-mingw32')

def run(c, **k):
    r = subprocess.run(c, capture_output=True, text=True, **k)
    if r.returncode: sys.exit('%s\n%s' % (' '.join(c)[:400], r.stderr[:4000]))
    if r.stderr.strip() and '-w' not in c: print(r.stderr[:3000])
    return r.stdout

def filter_vars(s):
    out, skip = [], False
    for l in s.split('\n'):
        t = l.strip()
        m = re.match(r'_?D_8[0-9A-F]{7}:', t)
        if m: skip = True; continue
        if re.match(r'\.(comm|globl|type|size|local|lcomm|def)\s+_?D_8[0-9A-F]{7}\b', t): continue
        if skip and re.match(r'\.(long|value|byte|zero|string|ascii|quad|align|space|word|float|double)\b', t): continue
        skip = False; out.append(l)
    return '\n'.join(out)

def compile_game(job):
    f, st = job
    rel = os.path.relpath(f, ROOT); src = open(f).read()
    for p, a, b in PATCHES:
        if p == rel:
            if a not in src: sys.exit('patch does not fit: ' + p + ': ' + a)
            src = src.replace(a, b)
    base = os.path.join(OBJ, ['', 'mem_', 'fmv_'][st] + os.path.basename(f)[:-2])
    key = hashlib.sha1((src + repr(GAME) + CC + open(__file__).read()).encode() + b''.join(open(h, 'rb').read() for h in HEAD)).hexdigest()
    if os.path.exists(base + '.o') and os.path.exists(base + '.key') and open(base + '.key').read() == key: return base + '.o'
    c = base + '.c'; open(c, 'w').write('#line 1 "%s"\n' % f + src)
    run([CC] + GAME + ['-I' + os.path.dirname(f), '-S', c, '-o', base + '.s'])
    s = filter_vars(open(base + '.s').read())
    if st: s = re.sub(r'\bfunc_(800E[0-9A-F]{4})\b', lambda m: m.group(0) + ['', '_mem', '_fmv'][st] if m.group(1) in OVL[st] else m.group(0), s) if not WIN else re.sub(r'_func_(800E[0-9A-F]{4})\b', lambda m: m.group(0) + ['', '_mem', '_fmv'][st] if m.group(1) in OVL[st] else m.group(0), s)
    open(base + '.s', 'w').write(s)
    run([CC, '-m32', '-c', base + '.s', '-o', base + '.o'])
    open(base + '.key', 'w').write(key)
    return base + '.o'

def compile_host(f):
    o = os.path.join(OBJ, 'pc_' + os.path.basename(f)[:-2] + '.o')
    deps = [f] + glob.glob(PORT + '/src/*.h') + glob.glob(PORT + '/draw/*.h') + [__file__]
    if os.path.exists(o) and all(os.path.getmtime(d) < os.path.getmtime(o) for d in deps): return o
    x = ['-I' + SDL + '/include/SDL2'] if WIN else []
    run([CC] + HOST + x + ['-c', f, '-o', o]); return o

# parts of DrawModel in the original; in port/draw/model.c and split.c they are ordinary C functions, never called from outside
INSIDE = set('80017048 8001899C 80019E40 80019E78 80019FBC 8001A0E4 8001A1D8 8001A210 8001C7E0 8001DBB8'.split())
HEAD = sorted(glob.glob(ROOT + '/include/*.h'))
def covered(d):  # addresses of functions C files define
    return {os.path.basename(f)[5:13] for f in glob.glob(d + '/*.c')}
def ovl_funcs(names):
    return {m for m in re.findall(r'^func_(800E[0-9A-F]{4})', open(os.path.join(ROOT, names)).read(), re.M)}
OVL = {}
def main():
    if WIN and not os.path.isdir(SDL): sys.exit('SDL2 is missing: see "Build" in port/README.md')
    host = [f for f in sorted(glob.glob(PORT + '/src/*.c') + glob.glob(PORT + '/draw/*.c')) if os.path.basename(f) not in (('plat_test.c', 'tests.c') if WIN else ('plat_sdl.c',))]
    if not WIN: host += glob.glob(PORT + '/test/*.c')
    marks = {}
    for f in host:
        for a, n in re.findall(r'PSX\(([0-9A-F]{8}), (\w+)\)', open(f).read()): marks[a] = n
    # functions of the two extra program files are renamed, because both use the same addresses
    for st, d in ((1, 'ovl_memory'), (2, 'ovl_fmv')):
        t = ''.join(open(f).read() for f in glob.glob(ROOT + '/src/' + d + '/*.c'))
        nm = open(os.path.join(ROOT, 'names_memory.txt' if st == 1 else 'names_fmv.txt')).read()
        OVL[st] = {a for a in covered(ROOT + '/src/' + d)} | {a for a, n in re.findall(r'^func_(800E[0-9A-F]{4}) (\w+)', nm, re.M) if a not in marks}
    jobs = [(f, 0) for f in sorted(glob.glob(ROOT + '/src/matched/*.c')) if os.path.basename(f)[:-2] not in SKIP]
    jobs += [(f, 1) for f in sorted(glob.glob(ROOT + '/src/ovl_memory/*.c'))] + [(f, 2) for f in sorted(glob.glob(ROOT + '/src/ovl_fmv/*.c'))]
    with cf.ThreadPoolExecutor(os.cpu_count()) as ex:
        objs = list(ex.map(compile_game, jobs)); objs += list(ex.map(compile_host, host))
    chdr = OBJ + '/chdr.o'
    if not os.path.exists(chdr): run([CC, '-m32', '-O2', '-w', '-msse2'] + (['-mstackrealign'] if WIN else []) + ['-I' + PORT + '/chdr/' + d for d in ('include', 'deps/miniz-3.1.2', 'deps/lzma-26.02/include', 'deps/zstd-1.6.0')] + ['-c', PORT + '/chdr/unity.c', '-o', chdr])
    objs.append(chdr)
    defined, undef = set(), set()
    for l in run([NM] + objs).split('\n'):
        p = l.split()
        if len(p) >= 2 and p[-2] in 'TtDdBbRr' and len(p) == 3: defined.add(p[2]) if p[1] in 'TDBR' else None
        elif len(p) == 2 and p[0] == 'U': undef.add(p[1])
    asm, table = ['\t.text'], []
    fre = re.compile(r'^' + U + r'func_(8[0-9A-F]{7})(_mem|_fmv)?$')
    for s in sorted(defined):
        m = fre.match(s)
        if m: table.append((m.group(1), s, {None: 0, '_mem': 1, '_fmv': 2}[m.group(2)]))
    have = {a for a, s, st in table if st == 0}
    for a, n in sorted(marks.items()):
        if a in have: sys.exit('two versions of ' + a)
        asm += ['\t.globl %sfunc_%s' % (U, a), '%sfunc_%s: jmp %s%s' % (U, a, U, n)]
        have.add(a); defined.add('%sfunc_%s' % (U, a))
        table.append((a, U + 'func_' + a, 0 if int(a, 16) < 0x800E3DD8 else 1 if a >= '800E8000' else 2))
    # drawing routines without a C version run on the small PS1 processor
    hand = re.findall(r'^nonmatching func_(\w{8})', open(ROOT + '/asm/main.s').read(), re.M) if os.path.exists(ROOT + '/asm/main.s') else []
    left = [a for a in hand if a not in have and a < '80020000' and a not in INSIDE]
    c = ['typedef unsigned u32; u32 interp_call(u32, const u32 *, int);'] + ['u32 func_%s(u32 a) { return interp_call(0x%s, &a, 15); }' % (a, a) for a in left]
    open(OBJ + '/hand.c', 'w').write('\n'.join(c) + '\n'); run([CC, '-m32', '-O2', '-w', '-c', OBJ + '/hand.c', '-o', OBJ + '/hand.o']); objs.append(OBJ + '/hand.o')
    for a in left: table.append((a, U + 'func_' + a, 0)); defined.add(U + 'func_' + a)
    miss = []
    for s in sorted(undef - defined):
        m = re.match(r'^' + U + r'(?:D|func|jtbl)_(8[0-9A-F]{7})$', s)
        if m: asm += ['\t.globl ' + s, '\t.set %s, 0x%s' % (s, m.group(1))]; miss.append(s) if 'func' in s else None
    if miss: print('called but not supplied (jumps into the extra program files are normal):', ' '.join(miss))
    if TEST: # a drawing routine can be run twice, as PS1 code and as C, and compared (see test/verify.c)
        for a, n in sorted(marks.items()):
            if a < '80020000' or a == '80094780': asm = [l if not l.startswith('func_%s:' % a) else 'func_%s: push $%s; push $0x%s; call verify_call; add $8, %%esp; ret' % (a, n, a) for l in asm]
    names = dict(re.findall(r'^func_(\w{8}) (\w+)', open(ROOT + '/names.txt').read(), re.M))
    asm += ['\t.data', '\t.align 4', '\t.globl %sfunc_table' % U, '%sfunc_table:' % U]
    strs = []
    for i, (a, s, st) in enumerate(sorted(table)): asm.append('\t.long 0x%s, %s, .Ln%d, %d' % (a, s, i, st)); strs.append('.Ln%d: .asciz "%s"' % (i, names.get(a, 'func_' + a)))
    asm += ['\t.long 0, 0, 0, 0'] + strs
    if not WIN: asm.append('\t.section .note.GNU-stack,"",@progbits')
    open(OBJ + '/syms.s', 'w').write('\n'.join(asm) + '\n'); run([CC, '-m32', '-c', OBJ + '/syms.s', '-o', OBJ + '/syms.o']); objs.append(OBJ + '/syms.o')
    exe = OUT + ('/MuppetRaceMania.exe' if WIN else '/mrm_test')
    if WIN: run([CC, '-m32', '-o', exe] + objs + ['-L' + SDL + '/lib', '-lmingw32', '-lSDL2main', '-l:libSDL2.a', '-mwindows', '-Wl,--large-address-aware,--disable-dynamicbase,--image-base,0x400000', '-static', '-s'] + '-lm -ldinput8 -ldxguid -ldxerr8 -luser32 -lgdi32 -lwinmm -limm32 -lole32 -loleaut32 -lshell32 -lsetupapi -lversion -luuid -lcomdlg32'.split())
    else: run(['gcc', '-m32', '-no-pie', '-rdynamic', '-o', exe] + objs + ['-lm', '-lpthread'])
    print('%s  (%d drawing routines still run as PS1 code)' % (os.path.relpath(exe, ROOT), len(left)))
main()
