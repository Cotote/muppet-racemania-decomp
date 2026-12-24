#!/usr/bin/env python3
"""prio.py FILE FUNC [N] - global-alloc view: every pseudo that got a hard reg, sorted by GCC's allocation
priority floor_log2(refs)*refs/live, with the variable it belongs to (from the first set in the RTL)."""
import subprocess,sys,re,os,math
f,fn=sys.argv[1:3]; N=int(sys.argv[3]) if len(sys.argv)>3 else 45
R=os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
os.makedirs('/tmp/prio',exist_ok=True); b='/tmp/prio/%d.i'%os.getpid()
subprocess.run(f'cpp -P -I {R}/include {f} > {b}; cd /tmp/prio; {R}/tools/gcc/2.7.2/cc1 -O2 -G8 -mips1 -mcpu=3000 -fgnu-linker -mno-abicalls -mgpopt -msoft-float -quiet -dl -dg {b} -o {b}.s',shell=True)
def sec(p):
    t=open(p).read(); i=t.index(';; Function '+fn); j=t.find(';; Function ',i+5); return t[i:j if j>0 else None]
l=sec(b+'.lreg'); g=sec(b+'.greg')
disp=dict(re.findall(r'(\d+) in (\d+)',g[g.index('Register dispositions'):].split('\n\n')[0]))
rows=[]
for m in re.finditer(r'^Register (\d+) used (\d+) times across (\d+) insns(.*)$',l,re.M):
    r,n,L,x=m.group(1),int(m.group(2)),int(m.group(3)),m.group(4)
    s=re.search(r'\(set \((?:reg|subreg)[^ ]* %s\)\s+(.{0,110})'%r,l,re.S)
    rows.append((int(math.log2(n))*n/L,r,n,L,disp.get(r,'?'),'v' if '/v:' in (re.search(r'\(reg(/v)?:\w+ %s\)'%r,l) or [''])[0] else ' ','local' if 'in block' in x else '',' '.join(s.group(1).split()) if s else ''))
for p,r,n,L,d,v,lo,e in sorted(rows,reverse=True)[:]:
    if lo and '-a' not in sys.argv: continue
    print('%.4f r%s%s refs %d live %d -> $%s  %s'%(p,r,v,n,L,d,e[:70])); N-=1
    if N<=0: break
subprocess.run(f'rm -f {b}*',shell=True)
