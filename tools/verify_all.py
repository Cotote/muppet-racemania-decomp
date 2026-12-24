#!/usr/bin/env python3
"""Re-verify every function in every src/matched, src/ovl_memory and src/ovl_fmv file (not just the one a file is named after).
- uses the --rodata address from a "verify-rodata:" comment if present
- a tail alias `func_B = func_A + OFF` (splat split one function in two) is checked by verifying
  func_A over OFF + size(func_B) bytes, so the tail's bytes are checked too."""
import glob, os, re, subprocess, sys
R = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
os.chdir(R)
sys.path.insert(0, os.path.join(R, 'tools'))
import match, names as symnames

def fsize(n):
    try:
        return match.func_size(n)
    except SystemExit:
        return None   # not its own entry in the asm (e.g. splat kept it inside the function before)
ok = bad = 0
OVL = os.environ.get('MRM_OVL', '')
for f in sorted(glob.glob('src/%s/*.c' % ('ovl_' + OVL if OVL else 'matched'))):
    t = symnames.expand(open(f).read(), OVL)
    ro = re.search(r'verify-rodata: (0x[0-9A-Fa-f]+)', t)
    names = []
    for n in re.findall(r'^(?!(?:static|extern) inline)\w[^;=\n]*?\b(func_[0-9A-F]{8})\s*\([^;]*\)\s*\{', t, re.M | re.S) + \
             re.findall(r'^"(func_[0-9A-F]{8}):\\n"', t, re.M):
        if n not in names:
            names.append(n)
    size = {n: fsize(n) for n in names}
    names = [n for n in names if size[n]]
    for a, p, off in re.findall(r'(func_[0-9A-F]{8}) = (func_[0-9A-F]{8}) \+ (0x[0-9A-Fa-f]+)', t):
        size[p] = max(size.get(p) or 0, int(off, 16) + (fsize(a) or 0))
    for n in names:
        cmd = ['python3', 'tools/verify.py', f, n, '-G0' if OVL else '-G8', '--asG', '0', '--size', hex(size[n])]
        if ro:
            cmd += ['--rodata', ro.group(1)]
        sd = re.search(r'verify-sdata: (0x[0-9A-Fa-f]+)', t)
        if sd:
            cmd += ['--sdata', sd.group(1)]
        r = subprocess.run(cmd, capture_output=True, text=True)
        line = (r.stdout + r.stderr).strip().split('\n')[0]
        if line.startswith('EXACT'):
            ok += 1
        else:
            bad += 1; print('%s %s: %s' % (f, n, line), flush=True)
print('%s: %d functions exact, %d not' % ({'': 'main program', 'memory': 'MEMORY.BIN', 'fmv': 'FMV.BIN'}[OVL], ok, bad), flush=True)
if not OVL:         # then the two code files from the disc, if they have been extracted
    for o in ('memory', 'fmv'):
        if os.path.exists('overlays/%s.bin' % o):
            subprocess.run([sys.executable, 'tools/verify_all.py'], env=dict(os.environ, MRM_OVL=o))
        else:
            print('overlays/%s.bin is missing: not checked (see README)' % o)
