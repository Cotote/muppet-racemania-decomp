#!/usr/bin/env python3
"""ghostmin.py FOUND.c CLEAN.c FAKED.c FUNC FRAME MAXDIFF OUT - undo every change of FOUND (a ghost3.py hit) against CLEAN that is
not needed to keep FRAME and at most MAXDIFF differing lines; shows what really makes the hidden slot."""
import sys,re,os,difflib,random
os.chdir(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))); A=sys.argv[:]; sys.argv=[A[0],A[2],A[3],A[4],'1','']
_s=open('tools/ghost2.py').read(); __file__=os.path.abspath('tools/ghost2.py'); exec(_s[:_s.index("h=[m for m")])
fn=A[4]; WF,MD=int(A[5]),int(A[6]); U=open(A[1]).read(); C=open(A[2]).read(); k=re.search(r'(?m)^[A-Za-z_][^;{}=#]*\b%s\([^;]*?\)\s*\{\n'%fn,C).end()
kU=re.search(r'(?m)^[A-Za-z_][^;{}=#]*\b%s\([^;]*?\)\s*\{\n'%fn,U).end(); H_=C[:k]
DE=re.compile(r'^    ((?:signed |unsigned )?(?:char|int|short)|[su](?:8|16|32)|[A-Z]\w*) (\**) ?(\w+)(\[\d+\])?;\s*$')
def sp(t):
    D={};b=[]; st=True
    for l in t.split('\n'):
        m=DE.match(l) if st else None
        if m: D[m[3]]=(m[1],m[2],m[4] or '')
        elif 'DECLS-' in l: continue
        else:
            if l.strip(): st=False
            b.append(l)
    return D,b
D,b=sp(U[kU:]); D0,b0=sp(C[k:])
def src(D,b): return H_+''.join('    %s %s%s%s;\n'%(D[v][0],D[v][1],v,D[v][2]) for v in D if re.search(r'(?<![\w.>])%s\b'%v,'\n'.join(b)))+'\n'.join(b)
def ok(D,b): a,fr=cc(src(D,b)); return a is not None and fr==WF and diff(a,TL)<=MD
def cost(D,b): return sum(1 for x in difflib.unified_diff(b0,b,lineterm='',n=0) if x[0]in'+-')+.2*sum(1 for v in D if v not in D0 or D[v]!=D0.get(v))
print('ok',ok(D,b),cost(D,b),flush=True); ch=True
while ch:
    ch=False; J=[]
    J0=[v for v in D if v not in D0]
    for v in J0:
        for w in list(D0)+[x for x in J0 if x!=v]:
            if D.get(w,D0.get(w))[1]=='' and w in (D|D0):
                E=dict(D); E.setdefault(w,D0.get(w)); E.pop(v); J.append((E,[re.sub(r'(?<![\w.>])%s\b'%v,w,l) for l in b]))
        Q=[i for i,l in enumerate(b) if re.search(r'(?<![\w.>])%s\b'%v,l)]
        for q in Q:
            m=re.match(r'^\s+%s = ([^=;]*);\s*$'%v,b[q])
            if m and q+1<len(b):
                for z in range(q+1,min(q+4,len(b))):
                    if re.search(r'(?<![\w.>])%s\b'%v,b[z]):
                        c=list(b); c[z]=re.sub(r'(?<![\w.>])%s\b'%v,lambda _:m[1],c[z]); del c[q]; J.append((dict(D),c)); break
    for t,i1,i2,j1,j2 in difflib.SequenceMatcher(None,b0,b,autojunk=False).get_opcodes():
        if t!='equal': E=dict(D); [E.setdefault(v,D0[v]) for v in D0]; J.append((E,b[:j1]+b0[i1:i2]+b[j2:]))
    for i,l in enumerate(b):
        for m in re.finditer(r'\((?:u8|short|s8|u16|int)\)(?! ?\*)',l): c=list(b); c[i]=l[:m.start()]+l[m.end():]; J.append((dict(D),c))
        for m in re.finditer(r'(?<!\w)\(([\w.>\-\[\]]+)\)',l):
            if m[1] not in('u8','short','s8','u16','int','void'): c=list(b); c[i]=l[:m.start()]+m[1]+l[m.end():]; J.append((dict(D),c))
    for v in D:
        if v in D0 and D[v]!=D0[v]: E=dict(D); E[v]=D0[v]; J.append((E,b))
    cu=cost(D,b); J=[(cost(*j),n,j) for n,j in enumerate(J)]; J=sorted([j for j in J if j[0]<cu],key=lambda j:j[:2])
    for c,n,j in J:
        if ok(*j): D,b=j; ch=True; print('%.1f'%c,flush=True); break
u=src(D,b); open(A[7],'w').write(u); print(ok(D,b)); print([(v,D[v]) for v in D if v not in D0 or D[v]!=D0[v]])
for l in difflib.unified_diff(b0,b,lineterm='',n=1): print(l)
