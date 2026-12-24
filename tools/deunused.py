#!/usr/bin/env python3
"""deunused.py - for each matched file with an `unused` local: drop it and see if writing shifts as divisions (or the other way round)
gives the original stack frame instead. Prints the files that stay EXACT."""
import re,subprocess,sys,os,itertools,glob
from concurrent.futures import ThreadPoolExecutor
os.chdir(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
def ver(t,fn,ex,tag):
    p=f'/tmp/du_{tag}.c'; open(p,'w').write(t); o=subprocess.run(['python3','tools/verify.py',p,fn,'-G8','--asG','0']+ex,capture_output=True,text=True).stdout; os.remove(p)
    m=re.search(r'(\d+) words',o); return 0 if o.startswith('EXACT') else int(m[1]) if m else 9999
def work(f):
    s=open(f).read(); fn=re.search(r'func_[0-9A-F]{8}',f)[0]; ex=[]
    m=re.search(r'verify-rodata: (0x\w+)',s); ex+=['--rodata',m[1]] if m else []
    m=re.search(r'verify-sdata: (0x\w+)',s); ex+=['--sdata',m[1]] if m else []
    tag=fn; r0=ver(s,fn,ex,tag); t=re.sub(r'\n[ \t]*(?:int|short|char) unused\[\w+\];[^\n]*','',s)
    if r0: return fn,'cannot check',r0
    d0=ver(t,fn,ex,tag)
    if d0==0: return fn,'NOT NEEDED AT ALL',t
    b=t.index('{',t.index('func_' if 0 else fn) if fn in t else 0)
    S=[]
    for m in re.finditer(r'(?<![<>]) (>>) (\d+)\b| (/) (0x[0-9A-Fa-f]+|\d+)\b| (<<) (\d+)\b',t):
        if m[1]: S.append((m.start(),m.end(),f' / {1<<int(m[2])}'))
        elif m[3]:
            n=int(m[4],0)
            if n and n&(n-1)==0: S.append((m.start(),m.end(),f' >> {n.bit_length()-1}'))
    def ap(es):
        v=t
        for a,e,x in sorted(es,reverse=True): v=v[:a]+x+v[e:]
        return v
    best=[]
    for e in S:
        d=ver(ap([e]),fn,ex,tag)
        if d==0: return fn,'SOLVED '+e[2],ap([e])
        if d<=d0: best.append((e,d))
    if len(best)>1:
        for k in range(2,min(4,len(best))+1):
            for c in itertools.islice(itertools.combinations([e for e,_ in best],k),60):
                if ver(ap(c),fn,ex,tag)==0: return fn,f'SOLVED x{k}',ap(c)
    return fn,f'no ({len(S)} sites, {len(best)} harmless, {d0} words)',None
if __name__=='__main__':
    F=[f for f in sorted(glob.glob('src/matched/*.c')) if re.search(r'\bunused\[',open(f).read())]
    with ThreadPoolExecutor(2) as ex:
        for fn,r,t in ex.map(work,F):
            print(fn,r if isinstance(t,(str,type(None))) else (r,t),flush=True)
            if isinstance(t,str): open(f'/tmp/du_ok_{fn}.c','w').write(t)
