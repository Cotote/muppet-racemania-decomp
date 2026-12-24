#!/usr/bin/env python3
"""mtxsearch.py KEY SECS SEED - annealing search over the shape of the unrolled rotation-matrix builders:
which variable each of the 18 numerators lives in, inlining, row order, trig type. Scores cc1 output directly
(no maspsx/as), so ~100 tries/s. KEY: 3e | 24a | 24e | 245. Best file -> scratch/w/mtx_KEY_SEED.c"""
import subprocess,sys,re,random,math,time,os,pickle
R=os.path.dirname(os.path.dirname(os.path.abspath(__file__))); os.chdir(R); sys.path.insert(0,'tools')
import match,adiff
CC=[R+'/tools/gcc/2.7.2/cc1','-O2','-G8','-mips1','-mcpu=3000','-fgnu-linker','-mno-abicalls','-mgpopt','-msoft-float','-quiet']
F={'3e':('func_8003E59C','yzx',224*4,0),'24a':('func_80024AB4','yxz',None,0),'24e':('func_80024E40','zxy',None,0),'245':('func_80024594','yzx',328*4,1)}
NEG={'y':0,'z':1,'x':1}
AX={'x':(1,2),'y':(0,2),'z':(0,1)}
def norm(op,a):
    r=re.findall(r'\$(\d+|sp|fp|0)',a); r=[{'sp':'29','fp':'30'}.get(x,x) for x in r]
    if '1' in r or op in('nop','lui','break') or op[0] in '.#': return None
    if op=='sll' and r[:2]==['0','0']: return None
    if op in('la','li') : return op+r[0]
    if op[0] in 'ls' and op in('lw','lh','lhu','lb','lbu','sw','sh','sb'):
        m=re.search(r',\s*(-?\d+)\(\$(sp|29)\)',a); return op+r[0]+('@'+m[1] if m else '')
    op={'addiu':'addu','slti':'slt','move':'addu','subu':'subu','negu':'negu','ori':'or','andi':'and'}.get(op,op)
    if op=='subu' and r[:2]==['29','29'] : op='addu'
    r=[x for x in r if x!='0']
    return op+' '+','.join(r)
def toks(lines):
    o=[]
    for l in lines:
        l=l.strip()
        if not l or l[0] in '.#$' or l.endswith(':'): continue
        p=l.split(None,1); t=norm(p[0],p[1] if len(p)>1 else '')
        if t: o.append(t)
    return o
def lcs(a,b):
    P={}
    for i,x in enumerate(a): P[x]=P.get(x,0)|1<<i
    V=(1<<len(a))-1; M=V
    for y in b:
        u=V&P.get(y,0); V=((V+u)|(V-u))&M
    return len(a)-bin(V).count('1')
def target(k):
    fn,_,sz,_s=F[k]
    if k=='24a': sz=0x80024E40-0x80024AB4
    if k=='24e': sz=0x80024AB4+446*4-0x80024E40
    w=match.target_words(fn,sz); L=adiff.disasm(w); out=[]
    for l in L:
        p=l.split(' ',1)
        if p[0]=='addiu' and re.match(r'\$\d+,\$0,',p[1]): out.append('li '+p[1]); continue
        out.append(l if l!='?' else 'nop')
    return toks(out)
class S: pass
def new(k):
    s=S(); s.v=[[i for i in range(6)] for _ in range(3)]; s.inl=[[0]*3 for _ in range(3)]; s.ro=[[0,1,2] for _ in range(3)]; s.wo=[[0,1,2] for _ in range(3)]
    s.lay=[0,0,0]; s.neg=0; s.tt='int'; s.st='int'; s.trig=[0,1,2]; s.cp=[0,0,0]; s.pm=[[0,1,2,3,4,5] for _ in range(3)]; return s
def cl(s):
    n=S(); n.__dict__={k:([list(x) if isinstance(x,list) else x for x in v] if isinstance(v,list) else v) for k,v in s.__dict__.items()}; return n
def src(s,k):
    fn,steps,_,sc=F[k]; m=lambda i,j:f'm.m[{i}][{j}]'
    if sc:
        o='''typedef struct { u16 vx, vy, vz, pad; } Ang;
typedef struct { int vx, vy, vz, pad; } Vec;
typedef struct { u8 pad[0x442]; short f442; u8 pad444[0x464 - 0x444]; u16 f464; } Car;
'''
        sig=f'void {fn}(Ang *r, MATRIX *out, Car *p) {{\n    MATRIX m;\n    Vec sc;\n    short l;\n'
    else: o='';sig=f'void {fn}(short ax, short ay, short az, MATRIX *out) {{\n    MATRIX m;\n'
    o='#include "common.h"\nextern short D_800A88C0[];\nextern short *D_800AFF20;\n'+o+sig+f'    {s.st} sx, cx, sy, cy, sz, cz;\n'
    used=sorted({x for i in range(3) for r in range(3) for j,x in enumerate(s.v[i][2*r:2*r+2]) if not(j==0 and s.inl[i][r])})
    o+=f'    {s.tt} '+', '.join(f't{x}' for x in used)+';\n\n'
    for a in [ 'xyz'[i] for i in s.trig]:
        A=f'r->v{a} & 0xFFF' if sc else 'a'+a; d='/ 4' if sc else '>> 2'
        o+=f'    s{a} = D_800A88C0[{A}] {d};\n    c{a} = D_800AFF20[{A}] {d};\n'
    if sc: o+='''    l = p->f464 + 0x1000;
    if (l < 0x400)
        l = 0x400;
    sc.vx = (p->f442 << 12) / 4096;
    sc.vy = l * p->f442 / 4096;
    sc.vz = (p->f442 << 12) / 4096;
'''
    D=['sc.vx','sc.vy','sc.vz'] if sc else ['4096']*3
    o+=''.join(f'    {m(i,j)} = {D[i] if i==j else 0};\n' for i in range(3) for j in range(3))
    for n,a in enumerate(steps):
        p,q=AX[a]; sn,cn='s'+a,'c'+a
        def e(r):
            A,B=m(r,p),m(r,q)
            if NEG[a]: return f'{A} * {cn} - {B} * {sn}',f'{A} * {sn} + {B} * {cn}'
            return f'{A} * {cn} + {B} * {sn}',[f'-({A} * {sn}) + {B} * {cn}',f'{B} * {cn} - {A} * {sn}'][s.neg]
        P={};Q={};WP={};WQ={}
        for r in range(3):
            x,y=e(r); vp,vq=s.v[n][2*r],s.v[n][2*r+1]
            P[r]='' if s.inl[n][r] else f'    t{vp} = {x};\n'; Q[r]=f'    t{vq} = {y};\n'
            WP[r]=f'    {m(r,p)} = ({x}) / 4096;\n' if s.inl[n][r] else f'    {m(r,p)} = t{vp} / 4096;\n'; WQ[r]=f'    {m(r,q)} = t{vq} / 4096;\n'
        wo=s.wo[n]; N=[P[0],Q[0],P[1],Q[1],P[2],Q[2]]; o+=''.join(N[i] for i in s.pm[n])
        o+=''.join(WP[r]+WQ[r] for r in wo)
    o+=''.join(f'    out->m[{i}][{j}] = {m(j,i)};\n' for i in range(3) for j in range(3))+'}\n'
    return o
HDR=None
def score(s,T,To,k):
    global HDR
    c=src(s,k)
    if HDR is None: HDR=subprocess.run(['cpp','-P','-undef','-nostdinc','-D__GNUC__=2','-Dmips','-D__mips__','-I','include'],input='#include "common.h"\n',capture_output=True,text=True).stdout
    r=subprocess.run(CC,input=c.replace('#include "common.h"\n',HDR),capture_output=True,text=True)
    t=toks(r.stdout.split('\n'))
    if not t: return -1,c
    to=[x.split(' ')[0].split('@')[0].rstrip('0123456789') for x in t]
    return lcs(T,t)+1.5*lcs(To,to)-0.7*abs(len(t)-len(T)),c
def mut(s,k):
    s=cl(s); x=random.random(); n=random.randrange(3)
    if x<.42:
        i=random.randrange(6); w=random.randrange(12); 
        if w in s.v[n]: j=s.v[n].index(w); s.v[n][j]=s.v[n][i]
        s.v[n][i]=w
    elif x<.55: i,j=random.sample(range(6),2); s.v[n][i],s.v[n][j]=s.v[n][j],s.v[n][i]
    elif x<.70: r=random.randrange(3); s.inl[n][r]^=1
    elif x<.88:
        i,j=random.sample(range(6),2); s.pm[n].insert(j,s.pm[n].pop(i))
    elif x<.93: random.shuffle(s.wo[n])
    elif x<.95: s.neg^=1
    elif x<.97: s.st='short' if s.st=='int' else 'int'
    else: random.shuffle(s.trig)
    return s
if __name__=='__main__':
    k,secs,seed=sys.argv[1],float(sys.argv[2]),int(sys.argv[3]); random.seed(seed)
    T=target(k); To=[x.split(' ')[0].split('@')[0].rstrip('0123456789') for x in T]
    pk=f'scratch/w/mtx_{k}.pkl'; cur=new(k)
    if len(sys.argv)>4 and os.path.exists(pk): cur=S(); cur.__dict__=pickle.load(open(pk,'rb'))[1]
    hot=float(sys.argv[4]) if len(sys.argv)>4 else 2.5
    cs,c=score(cur,T,To,k); best=cs; t0=time.time(); n=0; top=2.5*len(T); last=t0
    print('target',len(T),'max',top,'start',cs,flush=True)
    while time.time()-t0<secs:
        tm=hot*(1-(time.time()-t0)/secs)+.15
        m=mut(cur,k)
        if random.random()<.3: m=mut(m,k)
        v,c=score(m,T,To,k); n+=1
        if v>=cs or random.random()<math.exp((v-cs)/tm):
            cur,cs=m,v
            if v>best:
                best=v; open(f'scratch/w/mtx_{k}_{seed}.c','w').write(c)
                if not os.path.exists(pk) or pickle.load(open(pk,'rb'))[0]<v: pickle.dump((v,m.__dict__),open(pk,'wb'))
                if time.time()-last>20: print(round(time.time()-t0),n,best,flush=True); last=time.time()
        if best>=top: break
    print('final',k,seed,n,best,'/',top)
