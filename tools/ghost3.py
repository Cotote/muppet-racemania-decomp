#!/usr/bin/env python3
"""ghost3.py CLEAN.c FAKED.c FUNC SECS SEED - random walk over sources that compile to the same code as FAKED (stack offsets
ignored), looking for one with the same frame size. Steps: split / merge / retype a local, hoist or inline a temp, add or drop
a cast, split `v = a op b` in two, move a declaration. A walk crosses combinations that single edits (ghost2.py) cannot."""
import sys,re,os,random,time
os.chdir(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))); A=sys.argv[:]; sys.argv=[A[0],A[1],A[2],A[3],'1','']
_s=open('tools/ghost2.py').read(); __file__=os.path.abspath('tools/ghost2.py'); exec(_s[:_s.index("h=[m for m")])
fn=A[3]; secs=float(A[4]); seed=int(A[5]); random.seed(seed)
P=r'(?:[A-Za-z_]\w*(?:(?:->|\.)\w+|\[[^\[\]]*\])*|\d\w*)'
exec(_s[_s.index("SUB=re.compile"):_s.index("def subs(l)")]); exec(_s[_s.index("def subs(l)"):_s.index("for n in range(st,e):")])
d=re.search(r'(?m)^[A-Za-z_][^;{}=#]*\b%s\([^;]*?\)\s*\{\n'%fn,S); H_,B=S[:d.end()],S[d.end():]; e=B.index('\n}'); B,T_=B[:e],B[e:]
DE=re.compile(r'^    ((?:signed |unsigned )?(?:char|int|short)|[su](?:8|16|32)|[A-Z]\w*) ([^;=()]+);\s*(?:/\*.*\*/)?$')
D=[];b=[];st=True
for l in B.split('\n'):
    m=DE.match(l) if st else None
    if m:
        for v in m[2].split(','):
            v=v.strip(); D.append((m[1]+(' '+'*'*v.count('*') if '*' in v else ''),v.replace('*','').strip()))
    else:
        if l.strip() and not l.strip().startswith('/*'): st=False
        b.append(l)
IT=('int','short','u8','u16','signed char','unsigned short','unsigned int','s8')
sb=lambda t,a,c:re.sub(r'(?<![\w.>])%s\b'%re.escape(a),c,t)
mk=lambda D,b:H_+''.join(f'    {t} {v};\n' for t,v in D)+'\n'.join(b)+T_
def mut(D,b):
    D=list(D); b=list(b); x=random.random(); I=[k for k,(t,v) in enumerate(D) if t in IT and '[' not in v]
    if x<.25:                                # split at an assignment, maybe with another type
        i=random.choice(I); t,v=D[i]; Q=[k for k,l in enumerate(b) if re.search(r'(?<![\w.>])%s = '%re.escape(v),l)]
        if not Q: return None
        k=random.choice(Q); n=re.sub(r'_\d+$','',v)+'_%d'%random.randrange(2,60)
        if any(y==n for _,y in D): return None
        hi=random.choice([q for q in Q if q>k]+[len(b)]); b[k]=re.sub(r'(?<![\w.>])%s = '%re.escape(v),n+' = ',b[k],count=1)
        for q in range(k+1,hi): b[q]=sb(b[q],v,n)
        D.insert(random.randrange(len(D)+1),(random.choice([t,t,'int','short','u8','s8','u16']),n))
    elif x<.35:
        i,j=random.sample(I,2); b=[sb(l,D[j][1],D[i][1]) for l in b]; del D[j]
    elif x<.55:
        i=random.choice(I); D[i]=(random.choice(['int','short','u8','s8','u16']),D[i][1])
    elif x<.75:                              # hoist
        C=[k for k,l in enumerate(b) if l.strip() and not SK.match(l)]; n=random.choice(C); l=b[n]; s=subs(l)
        if not s: return None
        a,c=random.choice(s); back=random.choice((0,0,0,1,2)); q=n-back
        if q<1 or re.match(r'\s*(for|while|\} while|\} else)',l) or back and not all(re.match(r'^\s+[^{}]*;\s*$',b[k]) for k in range(q,n)) or n and not re.search(r'[;{}]\s*(/\*.*\*/)?$',b[q-1]): return None
        nm='gh%d'%random.randrange(9); ind=re.match(r'\s*',b[q])[0]; t=l[a:c]; b[n]=l[:a]+nm+l[c:]; b.insert(q,f'{ind}{nm} = {t};')
        if not any(y==nm for _,y in D): D.insert(random.randrange(len(D)+1),(random.choice(['int','short','u8','s8','u16']),nm))
    elif x<.85:                              # cast
        C=[k for k,l in enumerate(b) if l.strip() and not SK.match(l)]; n=random.choice(C); l=b[n]
        if random.random()<.4 and re.search(r'\((u8|short|s8|u16|int)\)',l): m=random.choice(list(re.finditer(r'\((u8|short|s8|u16|int)\)(?! \*)',l))); b[n]=l[:m.start()]+l[m.end():]
        else:
            s=subs(l)
            if not s: return None
            a,c=random.choice(s); b[n]=l[:a]+'(%s)'%random.choice(['short','u8','int','u16','s8'])+l[a:c]+l[c:]
    elif x<.95:                              # inline a temp used once
        i=random.choice(I); v=D[i][1]; Q=[k for k,l in enumerate(b) if re.search(r'(?<![\w.>])%s\b'%re.escape(v),l)]
        if len(Q)!=2: return None
        m=re.match(r'^\s+%s = ([^=;]*);\s*$'%re.escape(v),b[Q[0]])
        if not m: return None
        b[Q[1]]=sb(b[Q[1]],v,'('+m[1]+')'); del b[Q[0]]; del D[i]
    else: D.insert(random.randrange(len(D)),D.pop(random.randrange(len(D))))
    return D,b
TL=CL   # same code as FAKED apart from label numbers (checked with verify.py)
def sc(D,b): a,fr=cc(mk(D,b)); dd=diff(a,TL); return dd+3*abs(TF-fr)/8 if a else 1e9,dd,fr
cur=sc(D,b); print('start',cur,flush=True); best=cur; t0=time.time(); n=0; Z=(D,b); seen=set(); bz=Z; BF={}
while time.time()-t0<secs:
    s=Z
    for _ in range(random.choice((1,1,1,2,3))): s=mut(*s) or s
    u=mk(*s); h=hash(u)
    if h in seen: continue
    seen.add(h); c=sc(*s); n+=1
    if c[2]>CF and c[1]<BF.get(c[2],9):
        BF[c[2]]=c[1]; open(f'scratch/w/g3_{fn}_{seed}_{c[2]}.c','w').write(u); print('..',int(time.time()-t0),n,c,flush=True)
    if c[0]<=cur[0] or random.random()<.01 and c[0]<cur[0]+5: Z=s; cur=c
    if c[0]<best[0]: best=c; bz=s; open(f'scratch/w/g3_{fn}_{seed}.c','w').write(u)
    if c[1]==0 and c[2]==TF: print('FOUND',f'scratch/w/g3_{fn}_{seed}.c',flush=True); break
    if n%500==0: Z,cur=bz,best
print('best',best,'tried',n)
