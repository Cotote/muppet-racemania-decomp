#!/usr/bin/env python3
"""mergehc.py FILE.c FUNC SECS [SEED] - hill-climb on the EXACT number of differing words, using only edits a programmer
could have made: share one variable for two jobs, split a variable, change int/short/u8/u16, reorder declarations.
Walks along equal scores, so it can cross plateaus. Best file: scratch/w/mhc_FUNC_SEED.c
This solved the last stretch of func_8007D660, where LCS-style scores (defake.py) drifted into nonsense."""
import sys,re,os,random,subprocess,time
R=os.path.dirname(os.path.dirname(os.path.abspath(__file__))); os.chdir(R)
f,fn,secs=sys.argv[1],sys.argv[2],float(sys.argv[3]); seed=int(sys.argv[4]) if len(sys.argv)>4 else 1
random.seed(seed); S=open(f).read()
X=[]
for k in ('rodata','sdata'):
    m=re.search(r'verify-%s: (0x[0-9A-Fa-f]+)'%k,S)
    if m: X+=['--'+k,m[1]]
d=re.search(r'(?m)^[A-Za-z_][^;{}=#]*\b%s\([^;]*?\)\s*\{\n'%fn,S); H,B=S[:d.end()],S[d.end():]; e=B.index('\n}'); B,T=B[:e],B[e:]
DE=re.compile(r'^    ((?:signed |unsigned )?(?:char|int|short)|[su](?:8|16|32)|[A-Z]\w*) ([^;=()]+);')
D=[];b=[];st=True
for l in re.sub(r'(?m)^(    [\w \*]+(?:, *\w+)*;) (?=\w[\w ]* \w+;)',r'\1\n    ',B).split('\n'):
    m=DE.match(l) if st else None
    if m:
        for v in m[2].split(','):
            v=v.strip(); s='*'*v.count('*'); D.append((m[1]+(' '+s if s else ''),v.replace('*','').strip()))
    else:
        if l.strip(): st=False
        b.append(l)
b='\n'.join(b); IT=('int','short','u8','u16','unsigned short','signed char','unsigned int')
sub=lambda t,a,c:re.sub(r'(?<![\w.>])%s\b'%re.escape(a),c,t)
mk=lambda D,b:H+''.join(f'    {t} {v};\n' for t,v in D)+b+T
def num(u):
    p=f'/tmp/mhc_{fn}_{seed}.c'; open(p,'w').write(u)
    o=subprocess.run(['python3','tools/verify.py',p,fn,'-G8','--asG','0']+X,capture_output=True,text=True).stdout; m=re.search(r'(\d+) words',o)
    return 0 if o.startswith('EXACT') else int(m[1]) if m else 9999
def mut(D,b):
    D=list(D); x=random.random(); i=random.randrange(len(D)); t,v=D[i]
    if x<.35:
        c=[j for j in range(len(D)) if j!=i and '[' not in D[j][1]+v and (D[j][0]==t or (D[j][0] in IT and t in IT))]
        if not c: return None
        j=random.choice(c); b=sub(b,D[j][1],v); del D[j]
    elif x<.6:
        L=b.split('\n'); A=[k for k,l in enumerate(L) if re.search(r'(?<![\w.>])%s = '%re.escape(v),l)]
        if len(A)<2: return None
        k=random.choice(A[1:]); v0=v; n=re.sub(r'\d+$','',v)+'_'+str(random.randrange(2,99))
        hi=random.choice([a for a in A if a>k]+[len(L)]); L[k]=re.sub(r'(?<![\w.>])%s = '%re.escape(v),n+' = ',L[k],count=1)
        for q in range(k+1,hi): L[q]=sub(L[q],v,n)
        b='\n'.join(L)
        if any(y==n for _,y in D): return None
        D.append((t,n))
    elif x<.8:
        if t not in IT: return None
        D[i]=(random.choice(['int','short','u8','u16']),v)
    else: D.insert(random.randrange(len(D)),D.pop(i))
    return D,b
cur=best=num(mk(D,b)); BD=(D,b); t0=time.time(); n=0; print('start',cur,flush=True); cur<9999 or sys.exit('the parsed file does not compile: '+f); seen=set()
while time.time()-t0<secs and best:
    s=(D,b)
    for _ in range(random.choice((1,1,2))):
        r=mut(*s); s=r or s
    u=mk(*s)
    if u in seen: continue
    seen.add(u); c=num(u); n+=1
    if c<=cur or random.random()<.004 and c<cur+4: D,b=s; cur=c
    if c<best: best=c; BD=s; open(f'scratch/w/mhc_{fn}_{seed}.c','w').write(u); print(best,int(time.time()-t0),flush=True)
    if n%400==0: (D,b),cur=BD,best
print('best',best,'tried',n)
