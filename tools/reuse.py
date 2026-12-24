#!/usr/bin/env python3
"""reuse.py FILE.c FUNC VAR [VAR2..] - try giving VAR a second life: every statement / condition / argument of FUNC in turn
gets one of its values routed through VAR (GCC allocates and schedules a variable that is set twice differently from
one that is set once).  Prints the best results; best source -> scratch/w/reuse_FUNC.c"""
import sys,re,os,subprocess
from concurrent.futures import ThreadPoolExecutor
os.chdir(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
f,fn,VS=sys.argv[1],sys.argv[2],sys.argv[3:]; s=open(f).read()
m=re.search(r'verify-rodata: (0x[0-9A-Fa-f]+)',s); RO=['--rodata',m[1]] if m else []
h=[m for m in re.finditer(r'\b%s\('%fn,s)][-1].start(); st=s[:h].count('\n')+1; L=s.split('\n')
e=next(i for i in range(st,len(L)) if L[i]=='}'); J=[]
SUB=re.compile(r'(?<![\w.>&])(?:[a-zA-Z_]\w*(?:->\w+|\[[^\[\]]*\](?:\.\w+)?)+|D_\w+|0x[0-9A-F]+|\d+|[a-z]\w*)(?![\w\[.(]|->)(?! [-+*/|&]?=[^=])(?!\+\+|--)')
for v in VS:
    V=re.compile(r'\b%s\b'%v)
    for n in range(st,e):
        l=L[n]; ind=re.match(r'\s*',l)[0]
        if V.search(l) or not l.strip() or re.match(r'^\s+[\w ]+ \**\w+(, \**\w+)*;$',l) and '=' not in l and '(' not in l: continue
        if re.match(r'^\s*(case|default|else|\}|do|for|while|goto|break|return;|switch|#)',l): continue
        k=re.search(r'(?<![=!<>])=(?!=)',l); lo=k.end() if k else 0
        for x in SUB.finditer(l):
            if x.start()<lo or x[0] in('if','return','int','short'): continue
            J.append((f'{v} @{n+1} {x[0]}: {l.strip()[:70]}','\n'.join(L[:n]+[f'{ind}{v} = {x[0]};',l[:x.start()]+v+l[x.end():]]+L[n+1:])))
        m=re.match(r'^(\s+)([^=;]*[\w\])]) = ([^=;]+);$',l)
        if m and not re.fullmatch(r'[\w\->.]+',m[3]): J.append((f'{v} @{n+1} whole: {l.strip()[:70]}','\n'.join(L[:n]+[f'{ind}{v} = {m[3]};',f'{ind}{m[2]} = {v};']+L[n+1:])))
        m=re.match(r'^(\s+)(\S+)(\+\+|--);$',l)
        if m: J.append((f'{v} @{n+1} inc: {l.strip()}','\n'.join(L[:n]+[f'{ind}{v} = {m[2]} {m[3][0]} 1;',f'{ind}{m[2]} = {v};']+L[n+1:])))
def go(z):
    n,(k,u)=z; p=f'/tmp/ru_{fn}_{n}.c'; open(p,'w').write(u)
    r=subprocess.run(['python3','tools/verify.py',p,fn,'-G8','--asG','0']+RO,capture_output=True,text=True).stdout; os.remove(p)
    m=re.search(r'(\d+) words',r); return (0 if r.startswith('EXACT') else int(m[1]) if m else 9999,n)
with ThreadPoolExecutor(3) as ex: R=sorted(ex.map(go,enumerate(J)))
print(len(J),'tried'); [print(w,J[n][0]) for w,n in R[:12]]; open(f'scratch/w/reuse_{fn}.c','w').write(J[R[0][1]][1])
