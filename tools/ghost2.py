#!/usr/bin/env python3
"""ghost2.py CLEAN.c FAKED.c FUNC SECS [KINDS] - look for a natural hidden stack slot. CLEAN is the file without the fake,
FAKED the matching one. Every single edit of CLEAN is compiled; hits have the same code as FAKED (saved-register offsets ignored)
and a bigger frame than CLEAN. Kinds: c=cast a sub-expression, t=type of a local, s=split `v = a op b` into two steps on
one variable, h=hoist into a temp (int/short/u8/u16, 0-3 statements back), d=dead first set, r=reuse an existing local as temp"""
import sys,re,os,subprocess,time,hashlib
from concurrent.futures import ThreadPoolExecutor
os.chdir(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))); sys.path.insert(0,'tools')
from mtxsearch import CC
cf,ff,fn,secs=sys.argv[1],sys.argv[2],sys.argv[3],float(sys.argv[4]); KD=sys.argv[5] if len(sys.argv)>5 else 'ctshdr'
S=open(cf).read(); FK=open(ff).read()
def cc(u):
    pp=subprocess.run(['cpp','-P','-undef','-nostdinc','-D__GNUC__=2','-Dmips','-D__mips__','-I','include'],input=u,capture_output=True,text=True).stdout
    r=subprocess.run(CC,input=pp,capture_output=True,text=True); o=r.stdout; i=o.find('\n%s:'%fn)
    if i<0 or r.returncode: return None,-1
    o=o[i:o.find('.end\t'+fn,i)]; m=re.search(r'subu\s+\$sp,\$sp,(\d+)',o); fr=int(m[1]) if m else 0
    L=[]
    for l in o.split('\n'):
        l=l.split('#')[0].strip()
        if not l or l[0]=='.' and not l.startswith('.word'): continue
        # stack addresses of locals must match; only the saved-register area and the frame size may move
        l=re.sub(r'(\d+)\(\$sp\)',lambda m:('S-%d'%(fr-int(m[1])) if int(m[1])>=fr-40 else m[1])+'($sp)',l); l=re.sub(r'(\$sp,\$sp,)\d+',r'\1F',l); L.append(l)
    return L,fr
def diff(a,b):
    if a is None: return 9999
    # rename labels in order of appearance
    def rn(L):
        d={}; return [re.sub(r'\$L\w+',lambda m:d.setdefault(m[0],'L%d'%len(d)),l) for l in L]
    a,b=rn(a),rn(b); return sum(x!=y for x,y in zip(a,b))+abs(len(a)-len(b))
TL,TF=cc(FK); CL,CF=cc(S); print('target frame',TF,'clean frame',CF,'code diff',diff(CL,TL),flush=True)
h=[m for m in re.finditer(r'\b%s\('%fn,S)][-1].start(); st=S[:h].count('\n')+1; L=S.split('\n')
while not L[st-1].rstrip().endswith('{'): st+=1
e=next(i for i in range(st,len(L)) if L[i]=='}')
DE=re.compile(r'^(\s+)((?:unsigned |signed )?(?:int|short|char)|[su](?:8|16|32)) ([\w\s,]+);')
loc=[]
for i in range(st,e):
    m=DE.match(L[i])
    if m: loc+= [(i,m[2],v.strip()) for v in m[3].split(',')]
J=[]
def E(d,u):      # keep only the changed middle part
    a=0
    while a<len(L) and a<len(u) and L[a] is u[a]: a+=1
    b=0
    while b<len(L)-a and b<len(u)-a and L[-1-b] is u[-1-b]: b+=1
    J.append((d,a,b,u[a:len(u)-b]))
def text(z): return '\n'.join(L[:z[1]]+z[3]+L[len(L)-z[2]:])
P=r'(?:[A-Za-z_]\w*(?:(?:->|\.)\w+|\[[^\[\]]*\])*|\d\w*)'
SUB=re.compile(r'\((?!(?:int|short|u8|u16|char|s8|s16|void)\b)[^()=]*[^()=\s]\)|(?<![\w.>)&])%s(?: (?:<<|>>|\*|/|\+|-|&) %s)*(?![\w.\[(]|->)'%(P,P))
SK=re.compile(r'^\s*(case|default|else|\}|do\b|goto|break|continue|#|/\*|\*|[\w ]+ \**\w+(?:, ?\**\w+)*;)')
def subs(l):
    o=set()
    for x in SUB.finditer(l): o.add((x.start(),x.end()))
    for x in re.finditer(r'(?<![\w.>)&])'+P+r'(?![\w.\[(]|->)',l):
        if not re.fullmatch(r'\d\w*|if|for|while|return|sizeof|int|short|u8|u16|s8|char',x[0]): o.add((x.start(),x.end()))
    r=[]
    for a,b in sorted(o):
        t=l[a:b]
        if re.search(r'\+\+|--|"|==|!=|&&|\|\|',t) or re.match(r'\s*([-+*/|&^]|<<|>>)?=(?!=)',l[b:]) or l[b:b+2] in('++','--') or l[max(0,a-2):a] in('++','--') or re.search(r'&\s*$',l[:a]) and not re.search(r'[\w)] & $',l[:a]): continue
        r.append((a,b))
    return r
for n in range(st,e):
    l=L[n]
    if not l.strip() or SK.match(l) or DE.match(l): continue
    ind=re.match(r'\s*',l)[0]; simple=re.match(r'^\s+[^{}]*;\s*(/\*.*\*/)?$',l) and not re.match(r'\s*for\b',l)
    for a,b in subs(l):
        t=l[a:b]
        if 'c' in KD:
            for c in ('short','int','u16','u8','signed char'):
                u=L[:]; u[n]=l[:a]+f'({c}){t}'+l[b:]; E(f'c {n+1} ({c}){t}',u)
        if 'h' in KD or 'r' in KD:
            for back in range(4):
                q=n-back
                if q<=st or back and not re.match(r'^\s+[^{}]*;\s*(/\*.*\*/)?$',L[q]) or back and DE.match(L[q]): break
                if 'h' in KD:
                    for ty in ('int','short','u8','u16'):
                        u=L[:]; u[n]=l[:a]+'gh'+l[b:]; u[q:q]=[f'{ind}gh = {t};']; u[st:st]=[f'    {ty} gh;']; E(f'h {n+1} -{back} {ty} {t}',u)
                if 'r' in KD and back==0:
                    for _,ty,v in loc:
                        if re.search(r'(?<![\w.>])%s\b'%v,l): continue
                        u=L[:]; u[n]=l[:a]+v+l[b:]; u[q:q]=[f'{ind}{v} = {t};']; E(f'r {n+1} {v} {t}',u)
    m=re.match(r'^(\s+)([A-Za-z_]\w*) = (.*);\s*$',l)
    if 's' in KD and simple:
        m2=re.match(r'^(\s+)([^=]*?) = (.*);\s*$',l)
        if m2:
            tgt=m2[2]
            for x in re.finditer(r' (<<|>>|\*|/|\+|-|&|\|) ',m2[3]):
                A,B_=m2[3][:x.start()],m2[3][x.end():]
                if A.count('(')!=A.count(')') or B_.count('(')!=B_.count(')'): continue
                for ty in ('int','short'):
                    u=L[:]; u[n:n+1]=[f'{ind}gh = {A};',f'{ind}gh = gh {x[1]} ({B_});',f'{ind}{tgt} = gh;']; u[st:st]=[f'    {ty} gh;']; E(f's {n+1} {ty} {x[0]}',u)
                if re.fullmatch(r'\w+',tgt):
                    u=L[:]; u[n:n+1]=[f'{ind}{tgt} = {A};',f'{ind}{tgt} = {tgt} {x[1]} ({B_});']; E(f's {n+1} self {x[0]}',u)
    if 'd' in KD and m:
        for back in (0,1,2):
            if n-back<=st or DE.match(L[n-back]): break
            for val in ('0',):
                u=L[:]; u[n-back:n-back]=[f'{ind}{m[2]} = {val};']; E(f'd {n+1} -{back} {m[2]}',u)
if 't' in KD:
    for i,ty,v in loc:
        for t2 in ('int','short','u8','u16','signed char','unsigned int'):
            if t2!=ty:
                u=L[:]; m=DE.match(L[i]); vs=[x.strip() for x in m[3].split(',') if x.strip()!=v]
                u[i]=(f'{m[1]}{m[2]} {", ".join(vs)}; ' if vs else m[1])+f'{t2} {v};'; E(f't {i+1} {v} {ty}->{t2}',u)
import random; random.seed(1); random.shuffle(J)
print(len(J),'candidates',flush=True); t0=time.time(); nd=0; best=[]; NW=int(os.environ.get('NW','1'))
def go(z):
    if time.time()-t0>secs: return None
    a,fr=cc(text(z)); return (fr,diff(a,TL),z[0]) if fr>CF else (fr,99999,z[0])
with ThreadPoolExecutor(NW) as ex:
    for k,r in enumerate(ex.map(go,J)):
        if r is None: continue
        nd+=1
        if r[1]<99999:
            best.append(r+(k,))
            if r[1]<12: print('near',r,k,flush=True)
        if nd%2000==0: print('..',nd,int(time.time()-t0),flush=True)
        if r[1]==0:
            p=f'scratch/w/g2_{fn}_{k}.c'; open(p,'w').write(text(J[k])); print('HIT',r,p,flush=True)
best.sort(key=lambda r:r[1]); print('done',nd,'of',len(J),'bigger frames',len(best)); [print(b) for b in best[:12]]
