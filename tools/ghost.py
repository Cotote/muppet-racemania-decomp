#!/usr/bin/env python3
"""ghost.py FILE.c FUNC WANT - look for a natural 'ghost' stack slot: hoist one sub-expression of a statement into a
temp set 1-4 statements earlier (across a call).  combine folds the temp away again but its stack slot stays.
WANT = number of ghosts to find greedily (compares the frame size in cc1's output, then verify.py)."""
import sys,re,os,subprocess
from concurrent.futures import ThreadPoolExecutor
os.chdir(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))); sys.path.insert(0,'tools')
from mtxsearch import CC
f,fn=sys.argv[1:3]; s=open(f).read(); m=re.search(r'verify-rodata: (0x[0-9A-Fa-f]+)',s); RO=['--rodata',m[1]] if m else []
def words(u,t):
    p=f'/tmp/gh_{fn}_{t}.c'; open(p,'w').write(u); r=subprocess.run(['python3','tools/verify.py',p,fn,'-G8','--asG','0']+RO,capture_output=True,text=True).stdout; os.remove(p)
    m=re.search(r'(\d+) words',r); return 0 if r.startswith('EXACT') else int(m[1]) if m else 9999
def frame(u):
    pp=subprocess.run(['cpp','-P','-undef','-nostdinc','-D__GNUC__=2','-Dmips','-D__mips__','-I','include'],input=u,capture_output=True,text=True).stdout
    o=subprocess.run(CC,input=pp,capture_output=True,text=True).stdout; i=o.find('\n%s:'%fn); m=re.search(r'subu\s+\$sp,\$sp,(\d+)',o[i:]); return int(m[1]) if m else -1
h=[m for m in re.finditer(r'\b%s\('%fn,s)][-1].start(); st=s[:h].count('\n')+1; L=s.split('\n'); e=next(i for i in range(st,len(L)) if L[i]=='}')
base=frame(s); print('frame',base,'words',words(s,'b'),flush=True)
SUB=re.compile(r'\((?!int|short|u8|u16|char|s8)[^()=]*[^()=\s]\)|(?<![\w.>&(\[])[a-z]\w*(?:->\w+)*(?: (?:<<|>>|\*|/|\+|-|&) (?:\d+|0x[0-9A-Fa-f]+|[a-z]\w*(?:->\w+)*))+(?![\w.\[(]|->)')
J=[]
for n in range(st+1,e):
    l=L[n]
    if not l.strip() or re.match(r'^\s*(case|default|else|\}|do|for|while|goto|break|#|/\*|[\w ]+ \**\w+;)',l): continue
    for x in SUB.finditer(l):
        if re.search(r'\+\+|--|"|==|!=|<=|>=|&&|\|\||<(?!<)|>(?![>])(?<!-)',x[0].replace('->','')): continue
        for back in range(0,5):
            q=n-back
            if q<=st: break
            if back and not re.match(r'^\s+[^{}]*;\s*(/\*.*\*/)?$',L[q]) : break
            ind=re.match(r'\s*',L[q])[0]
            u=L[:]; u[n]=l[:x.start()]+'gh'+l[x.end():]; u[q:q]=[f'{ind}gh = {x[0]};']; u[st:st]=['    int gh;']; J.append((f'@{n+1} -{back} {x[0]} :: {l.strip()[:60]}','\n'.join(u)))
print(len(J),'candidates',flush=True)
def go(z): k,(d,u)=z; fr=frame(u); return (fr,words(u,k) if fr>base else 99999,d,k)
R=[]
with ThreadPoolExecutor(3) as ex:
    for r in ex.map(go,enumerate(J)):
        if r[0]>base and r[1]<60: print(r[:3],flush=True)
        R.append(r)
        if r[1]==0: open(f'scratch/nf/ghost_{fn}.c','w').write(J[r[3]][1])
R=[r for r in R if r[0]>base]; R.sort(key=lambda r:r[1]); print('best',[(r[0],r[1],r[2]) for r in R[:5]])
