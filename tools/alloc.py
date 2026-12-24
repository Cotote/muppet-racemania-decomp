#!/usr/bin/env python3
"""alloc.py FILE.c FUNC - the order GCC 2.7.2 hands out registers in (global.c): pseudo, refs, live length, priority, register
or MEM, and the first instruction that sets it. Higher priority = picked first."""
import sys,re,os,subprocess,math
os.chdir(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))); sys.path.insert(0,'tools')
from mtxsearch import CC
def alloc(u,fn,tag='a'):
    pp=subprocess.run(['cpp','-P','-undef','-nostdinc','-D__GNUC__=2','-Dmips','-D__mips__','-I','include'],input=u,capture_output=True,text=True).stdout
    d='/tmp/al_'+tag; os.makedirs(d,exist_ok=True); open(d+'/x.i','w').write(pp); subprocess.run(CC+['-dl','-dg','x.i','-o','x.s'],cwd=d,capture_output=True)
    l=open(d+'/x.i.lreg').read(); g=open(d+'/x.i.greg').read(); k=';; Function '+fn; l=l[l.index(k):]; g=g[g.index(k):]; l=l[:l.find(';; Function',20)] if l.find(';; Function',20)>0 else l; g=g[:g.find(';; Function',20)] if g.find(';; Function',20)>0 else g
    info={int(m[1]):(int(m[2]),int(m[3]),m[4].strip()) for m in re.finditer(r'\nRegister (\d+) used (\d+) times across (\d+) insns([^\n]*)',l)}
    al=re.search(r'regs to allocate:([^;]*)',g); order=[int(x) for x in re.findall(r'(?<![+(\d])(\d+)(?![\d)])',al[1])]
    q=g[g.index(';; Register dispositions'):]; disp={int(a):int(b) for a,b in re.findall(r'(\d+) in (\d+)',q[:q.index(';; Hard regs used')])}
    st={}
    for m in re.finditer(r'\(set \(reg(?:/v)?:(\w+) (\d+)\)\s*([^\n]*(?:\n[^\n]*){0,2})',l): st.setdefault(int(m[2]),m[1]+' '+re.sub(r'\s+',' ',m[3])[:90])
    return [(r,)+info.get(r,(0,1,''))[:2]+(math.floor(math.log2(max(info.get(r,(1,1))[0],1)))*info.get(r,(0,1))[0]/max(info.get(r,(0,1))[1],1),disp.get(r,'MEM'),st.get(r,'')) for r in order]
if __name__=='__main__':
    for r in alloc(open(sys.argv[1]).read(),sys.argv[2]): print('%5d refs %3d live %4d pri %.4f -> %-4s %s'%r)
