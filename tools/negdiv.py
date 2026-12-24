#!/usr/bin/env python3
"""negdiv.py CLEAN FAKED FUNC [pairs] - looks for hidden stack slots left by divisions of a negated value: rewrites every `E / C`, `E >> k`
(and the sum around it) in ways that mean the same, one at a time, and prints those that keep the code and move the frame."""
import sys,re,os,itertools
from concurrent.futures import ThreadPoolExecutor
os.chdir(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
base,fk,fn=sys.argv[1:4]
src=open('tools/ghost2.py').read(); g={'__file__':os.path.abspath('tools/x.py')}
sv=sys.argv; sys.argv=['x',base,fk,fn,'1','']; exec('import re,sys,itertools\n'+src[:src.index('import random; random.seed(1)')],g); sys.argv=sv
cc,diff,TF,CL=g['cc'],g['diff'],g['TF'],g['CL']
u=open(base).read(); body0=u.index('{',re.search(r'(?m)^void %s\('%fn,u).start())
def left(i):
    """start of the multiplicative operand ending at i (exclusive)"""
    j=i
    while 1:
        while u[j-1]==' ': j-=1
        while 1:                                  # postfix parts
            c=u[j-1]
            if c in ')]':
                d=0
                while 1:
                    j-=1
                    if u[j] in ')]': d+=1
                    elif u[j] in '([': d-=1
                    if d==0: break
                continue
            if c.isalnum() or c=='_': j-=1; continue
            if u[j-2:j]=='->' : j-=2; continue
            if c=='.' : j-=1; continue
            if u[j-2:j]=='++': j-=2; continue
            break
        while u[j-1] in '*' and (u[j-2] in '(,)=+-*' or (u[j-2]==' ' and u[j-3] in '(,=+-*/')): 
            j-=1
            while u[j-1]==')' and re.search(r'\((?:u8|s8|u16|s16|short|int|signed char|unsigned char)\)$',u[:j]): j=u.rindex('(',0,j)
        k=j
        while u[k-1]==' ': k-=1
        if u[k-1] in '*/' and u[k-2]==' ': j=k-1; continue
        return j
ops=[]
for m in re.finditer(r' (/|>>) (0x[0-9A-Fa-f]+|\d+)\b(?!\.)',u):
    if m.start()<body0: continue
    if u.count('/*',0,m.start())!=u.count('*/',0,m.start()): continue
    a=left(m.start()); ops.append((a,m.start(),m.end(),m[1],int(m[2],0)))
E=[]
for a,b,e,op,c in ops:
    x=u[a:b].strip(); neg=a>0 and u[a-1]=='-' and u[a-2] in '=( ,' 
    lead=u[:a].rstrip(); pre=lead[-2:] 
    C=[c] if op=='/' else [1<<c]
    forms=set()
    for n in C:
        forms|={f'-(-({x}) / {n})',f'-({x} / -{n})',f'-({x}) / -{n}',f'{x} / {n}'}
        mm=re.fullmatch(r'\(([^()]*(?:\([^()]*\)[^()]*)*?) - ([^()]*(?:\([^()]*\)[^()]*)*)\)',x)
        if mm: forms|={f'-({mm[2]} - {mm[1]}) / {n}' if ' + ' not in mm[2] else f'-({mm[2]} - ({mm[1]})) / {n}', f'-(({mm[2]}) - ({mm[1]})) / {n}', f'(-({mm[2]}) + {mm[1]}) / {n}', f'({mm[2]} - {mm[1]}) / -{n}'}
        if ' * ' in x:
            p=x.split(' * ',1); forms|={f'{p[0]} * -({p[1]}) / -{n}' if p[1].count('(')==p[1].count(')') else x, f'-(-({x})) / {n}'}
    if op=='/' and c&(c-1)==0: forms.add(f'{x} >> {c.bit_length()-1}')
    for f in forms: E.append((a,e,f))
    if lead.endswith('+=') : 
        i=lead.rindex('+='); E+= [(i,e,f'-= -({x}) / {n}'),(i,e,f'-= {x} / -{n}')]
    if lead.endswith('-=') :
        i=lead.rindex('-='); E+= [(i,e,f'+= -({x}) / {n}'),(i,e,f'+= {x} / -{n}')]
    if lead.endswith('+') : 
        i=len(lead)-1; E+= [(i,e,f'- -({x}) / {n}'),(i,e,f'- {x} / -{n}')]
    if lead.endswith('-') and not neg:
        i=len(lead)-1; E+= [(i,e,f'+ -({x}) / {n}'),(i,e,f'+ {x} / -{n}')]
    if neg: E+=[(a-1,e,f'{x} / -{n}'),(a-1,e,f'-({x} / {n})'),(a-1,e,f'-({x}) / {n}')]
E=sorted(set(E))
def ap(es):
    v=u
    for a,e,f in sorted(es,reverse=True): v=v[:a]+f+v[e:]
    return v
def go(es):
    try: x,fr=cc(ap(es)); return fr,diff(x,CL),es
    except Exception: return 0,9999,es
if __name__=='__main__':
    x,f0=cc(u); d0=diff(x,CL); print(len(ops),'divisions,',len(E),'edits; frame',f0,'want',TF,'diff',d0,flush=True)
    with ThreadPoolExecutor(2) as ex: R=list(ex.map(go,[(e,) for e in E]))
    H=[r for r in R if r[0]!=f0 and r[0]]; print('bad compiles',sum(r[1]==9999 for r in R)); H.sort(key=lambda r:r[1])
    for fr,d,es in H[:40]: a,e,f=es[0]; print(fr,d,'line',u.count('\n',0,a)+1,repr(u[a:e]),'=>',f)
