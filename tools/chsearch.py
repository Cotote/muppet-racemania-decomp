#!/usr/bin/env python3
"""chsearch.py TEMPLATE.c FUNC SECS SEED [HOT] - anneal over marked choices in a C template.
 Choice:  [[a||b||c]]            pick one alternative (may span lines / be empty)
 (choices may nest)
 Named:   [[$N: a||b||c]]        same index everywhere $N is used
 Vars:    <<v1,v2,..>>           (once, anywhere) names whose TYPES/ORDER of `int v;` one-per-line decls may be shuffled
Scores cc1 output directly (LCS of ops+regs, plus shape). Best -> scratch/w/ch_FUNC_SEED.c. Verify with verify.py."""
import sys,re,random,math,time,os,subprocess
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from mtxsearch import CC,toks,lcs
import match,adiff
tf,fn,secs,seed=sys.argv[1],sys.argv[2],float(sys.argv[3]),int(sys.argv[4]); hot=float(sys.argv[5]) if len(sys.argv)>5 else 2.5
random.seed(seed); t=open(tf).read()
L=adiff.disasm(match.target_words(fn,None)); out=[]
for l in L:
    p=l.split(' ',1); out.append('li '+p[1] if p[0]=='addiu' and re.match(r'\$\d+,\$0,',p[1]) else l if l!='?' else 'nop')
T=toks(out); opn=lambda X:[x.split(' ')[0].split('@')[0].rstrip('0123456789') for x in X]; To=opn(T)
names={}; cnt=[0]
def parse(s,i=0,depth=0):
    """-> (alternatives, end); each alternative = list of str | (name, alternatives). Choices may nest."""
    alts=[[]]; buf=''; br=0
    while i<len(s):
        two=s[i:i+2]
        if two=='[[':
            if buf: alts[-1].append(buf); buf=''
            m=re.match(r'\$(\w+):\s?',s[i+2:]); cnt[0]+=1; n=m[1] if m else '#%d'%cnt[0]
            al,i=parse(s,i+2+(m.end() if m else 0),depth+1); names[n]=max(names.get(n,0),len(al)); alts[-1].append((n,al)); continue
        if depth and two==']]' and br==0: alts[-1].append(buf); return alts,i+2
        if depth and two=='||': alts[-1].append(buf); buf=''; alts.append([]); i+=2; continue
        br+=(s[i]=='[')-(s[i]==']')
        buf+=s[i]; i+=1
    alts[-1].append(buf); return alts,i
tree=parse(t)[0][0]
def emit(nodes,st): return ''.join(x if isinstance(x,str) else emit(x[1][st[x[0]]%len(x[1])],st) for x in nodes)
keys=list(names); nd=re.search(r'(?m)^DECLS\n(.*?)^END\n',t,re.S)
def build(st,od):
    o=emit(tree,st); od=od or []
    m=re.search(r'(?m)^DECLS\n(.*?)^END\n',o,re.S)
    if m:
        d=m[1].rstrip('\n').split('\n')
        if len(od)!=len(d): od=list(range(len(d)))
        o=o[:m.start()]+'\n'.join(d[i] for i in od)+'\n'+o[m.end():]
    return o,od
def score(st,od):
    c,od=build(st,od)
    pp=subprocess.run(['cpp','-P','-undef','-nostdinc','-D__GNUC__=2','-Dmips','-D__mips__','-I',match.ROOT+'/include'],input=c,capture_output=True,text=True).stdout
    r=subprocess.run(CC,input=pp,capture_output=True,text=True); s=r.stdout; i=s.find('\n%s:'%fn); g=toks(s[i:].split('\n')) if i>=0 and not r.returncode else []
    if not g: return -1e9,c,od
    return lcs(T,g)+1.5*lcs(To,opn(g))-.7*abs(len(g)-len(T)),c,od
if __name__=='__main__':
    st={k:0 for k in keys}; cs,c,od=score(st,None); best=cs; print('choices',len(keys),'combos',math.prod(names.values()),'start',cs,'max',2.5*len(T),flush=True)
    if cs<0: sys.exit('template does not compile')
    t0=time.time(); n=0; seen={}
    B=(dict(st),c)
    while time.time()-t0<secs:
        tm=hot*(1-(time.time()-t0)/secs)+.1; s2=dict(st); o2=list(od)
        for _ in range(random.choice([1,1,1,2,3])):
            if len(od)>1 and random.random()<.25: o2.insert(random.randrange(len(od)),o2.pop(random.randrange(len(od))))
            else: k=random.choice(keys); s2[k]=random.randrange(names[k])
        key=(tuple(s2.values()),tuple(o2))
        if key in seen: v,c=seen[key]
        else: v,c,_=score(s2,o2); seen[key]=(v,c); n+=1
        if v>=cs or random.random()<math.exp((v-cs)/tm):
            st,od,cs=s2,o2,v
            if v>best: best=v; B=(dict(st),c); open(f'scratch/w/ch_{fn}_{seed}.c','w').write(c)
    print('final',n,best,{k:v for k,v in B[0].items()})
    if best>score({k:0 for k in keys},None)[0]: print(subprocess.run(['python3','tools/verify.py',f'scratch/w/ch_{fn}_{seed}.c',fn,'-G8','--asG','0'],capture_output=True,text=True).stdout[:90])
