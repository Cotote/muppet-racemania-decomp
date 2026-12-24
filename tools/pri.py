import re, sys, math
# usage: pri.py dir  -> prints pseudos crossing calls with priority, and final hard reg
d = sys.argv[1]
lreg = open(d + '/f.i.lreg').read()
greg = open(d + '/f.i.greg').read()
disp = {}
m = greg.split(';; Register dispositions:')[1]
for a, b in re.findall(r'(\d+) in (\d+)', m.split('\n\n')[0]):
    disp[int(a)] = int(b)
rows = []
for m in re.finditer(r'Register (\d+) used (\d+) times across (\d+) insns(.*?)\.\n', lreg):
    r, n, l, rest = int(m.group(1)), int(m.group(2)), int(m.group(3)), m.group(4)
    if 'in block' in rest: continue
    size = 1
    sm = re.search(r'(\d+) bytes', rest)
    calls = re.search(r'crosses (\d+) call', rest)
    p = math.floor(math.log2(n)) * n / l if n > 0 else 0
    rows.append((p, r, n, l, calls.group(1) if calls else '0', disp.get(r, '-'), rest.strip()))
rows.sort(reverse=True)
for row in rows:
    if row[4] != '0' or (len(sys.argv) > 2):
        print('%8.4f  r%-5d refs=%-4d len=%-5d calls=%-3s -> %s' % row[:6])
