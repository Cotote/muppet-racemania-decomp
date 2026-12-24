#!/usr/bin/env python3
"""defake.py FILE.c FUNC EXACT.c SECS SEED [HOT] - anneal over plain-C rewrites of FILE (merge/split variables, reorder
declarations/statements, swap operands, inline/extract temps) until it scores like EXACT.c (a matching version, e.g. one
with fakes; "-" = score against the target itself) and verify.py says EXACT; then reverts every change that isn't needed. Output scratch/nf/FUNC_SEED.c"""
import sys,re,random,math,time,os,subprocess,difflib
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from mtxsearch import CC,toks,lcs
import match,adiff
f,fn,ex,secs,seed=sys.argv[1],sys.argv[2],sys.argv[3],float(sys.argv[4]),int(sys.argv[5]); hot=float(sys.argv[6]) if len(sys.argv)>6 else 2.0
random.seed(seed); os.chdir(match.ROOT); base=open(f).read(); exs=open(ex).read() if ex!='-' else ''
m=re.search(r'verify-rodata: (0x[0-9A-Fa-f]+)',exs); RO=['--rodata',m[1]] if m else []
m=re.search(r'verify-sdata: (0x[0-9A-Fa-f]+)',base); RO+=['--sdata',m[1]] if m else []
out=[]
for l in adiff.disasm(match.target_words(fn,None)):
    p=l.split(' ',1); out.append('li '+p[1] if p[0]=='addiu' and re.match(r'\$\d+,\$0,',p[1]) else l if l!='?' else 'nop')
T=toks(out); opn=lambda X:[x.split(' ')[0].split('@')[0].rstrip('0123456789') for x in X]; To=opn(T)
def score(c):
    pp=subprocess.run(['cpp','-P','-undef','-nostdinc','-D__GNUC__=2','-Dmips','-D__mips__','-I','include'],input=c,capture_output=True,text=True).stdout
    r=subprocess.run(CC,input=pp,capture_output=True,text=True); s=r.stdout; i=s.find('\n%s:'%fn)
    if i<0 or r.returncode: return -1e9
    e=s.find('.end\t'+fn,i); g=toks(s[i:e].split('\n'))
    if len(T)>1.15*len(g): g=toks(s[i:].split('\n'))
    return lcs(T,g)+1.5*lcs(To,opn(g))-.7*abs(len(g)-len(T))
def exact(c):
    p=f'/tmp/df_{fn}_{seed}.c'; open(p,'w').write(c)
    return subprocess.run(['python3','tools/verify.py',p,fn,'-G8','--asG','0']+RO,capture_output=True,text=True).stdout.startswith('EXACT')
d=re.search(r'(?m)^[A-Za-z_][^;{}=#]*\b%s\([^;]*?\)\s*\{'%fn,base); S=d.end(); E=base.index('\n}',S)
DE=re.compile(r'^(\s+)((?:unsigned |signed )?(?:int|short|char|u8|s8|u16|s16|u32|s32|[A-Z]\w*)) (\**)(\w+);\s*(?:/\*.*\*/)?$')
def split_decls(b):
    o=[]
    for l in b:
        m=re.match(r'^(\s+)((?:unsigned |signed )?(?:int|short|char|u8|s8|u16|s16|u32|s32|[A-Z]\w*)) ([\w\s,\*]+);\s*(?:/\*.*\*/)?$',l)
        if m and ',' in m[3]: o+=[f'{m[1]}{m[2]} {v.strip()};' for v in m[3].split(',')]
        else: o.append(l)
    return o
head,tail=base[:S],base[E:]; B0=split_decls(base[S:E].split('\n'))
ST=re.compile(r'^\s+(?!return|goto|break|continue|case|default|else|if|for|while|do\b)[^{}]*;\s*$'); OPD=r'(?:[A-Za-z_]\w*(?:(?:->|\.)\w+|\[[^\[\]]*\])*|\d\w*|\([^()]*\))'
def decls(b): return [(i,m) for i,l in enumerate(b) if (m:=DE.match(l))]
def sub(b,a,c,lo=0,hi=None):
    r=re.compile(r'(?<![\w.>])%s\b(?!\()'%re.escape(a)); hi=len(b) if hi is None else hi
    return [r.sub(c,l) if lo<=i<hi and not DE.match(l) else l for i,l in enumerate(b)]
FOC=[int(x)-base[:S].count('\n')-1 for x in os.environ['FOC'].split('-')] if os.environ.get('FOC') else None   # source lines to favour
def pick(A):
    if FOC and random.random()<.85:
        B=[a for a in A if FOC[0]+OFF<=a<=FOC[1]+OFF]
        if B: return random.choice(B)
    return random.choice(A)
def mut(b):
    if random.random()<.15: return mut2(b)
    b=list(b); D=decls(b); x=random.random()
    if x<.05:                                    # drop a do {} while (0), or route a value through a variable
        W=[i for i,l in enumerate(b) if re.match(r'^\s*do \{(.*)\} while \(0\);',l)]
        if W and random.random()<.5:
            i=random.choice(W); b[i]=re.sub(r'do \{\s*(.*?)\s*\} while \(0\);',r'\1',b[i]); return b
        A=[i for i,l in enumerate(b) if re.match(r'^\s+[^=;]*[\w\])] = [^=;]*;$',l) and not DE.match(l)]
        if not A or not D: return None
        i=pick(A); m=re.match(r'^(\s+)([^=;]*[\w\])]) = ([^=;]*);$',b[i]); v=random.choice(D)[1][4]
        if re.fullmatch(r'\w+',m[2]): return None
        b[i:i+1]=[f'{m[1]}{v} = {m[3]};',f'{m[1]}{m[2]} = {v};'] if random.random()<.6 else [f'{m[1]}{m[2]} = {v} = {m[3]};']
    elif x<.24 and len(D)>1:                       # move a declaration
        i,_=random.choice(D); l=b.pop(i); D=decls(b); j=random.choice(D)[0] if D else i; 
        if re.match(r'\s*',b[j])[0]!=re.match(r'\s*',l)[0]: return None
        b.insert(j+random.randrange(2),l)
    elif x<.40 and len(D)>1:                     # merge two variables of one type
        i,m=random.choice(D); c=[(j,n) for j,n in D if n[4]!=m[4] and n[3]==m[3] and (n[2]==m[2])]
        if not c: return None
        j,n=random.choice(c); b=sub(b,n[4],m[4]); del b[j]
        if len(n[1])<len(m[1]): return None
    elif x<.54 and D:                            # split a variable from one assignment on
        i,m=random.choice(D); v=m[4]; A=[k for k,l in enumerate(b) if re.search(r'(?<![\w.>])%s = '%re.escape(v),l) and not DE.match(l)]
        if len(A)<2: return None
        k=random.choice(A); nx=[a for a in A if a>k]; hi=random.choice(nx) if nx and random.random()<.7 else len(b); nv=re.sub(r'\d+$','',v)+str(random.randrange(2,40))
        if any(n[4]==nv for _,n in D): return None
        u=[re.sub(r'(?<![\w.>])%s\b'%re.escape(v),nv,l) if k<q<hi and not DE.match(l) else l for q,l in enumerate(b)]
        u[k]=re.sub(r'(?<![\w.>])%s = '%re.escape(v),nv+' = ',b[k],count=1); b=u; b.insert(i,f'{m[1]}{m[2]} {m[3]}{nv};')
    elif x<.70:                                  # move a simple statement
        A=[i for i,l in enumerate(b) if ST.match(l) and not DE.match(l)]
        if not A: return None
        i=pick(A); j=i+random.choice([-3,-2,-1,-1,1,1,2,3])
        if not 0<=j<len(b) or not all(ST.match(b[k]) and not DE.match(b[k]) for k in range(min(i,j),max(i,j)+1)): return None
        b.insert(j,b.pop(i))
    elif x<.80:                                  # swap commutative operands
        i=pick(range(len(b))); M=list(re.finditer(r'(?<![\w)\]*/%%-] )(?<![*&!~-])(%s) ([+*&|]|==) (%s)(?! [*/%%\[]|\w|\[|\.|->)'%(OPD,OPD),b[i]))
        if not M or DE.match(b[i]): return None
        m=random.choice(M); b[i]=b[i][:m.start()]+f'{m[3]} {m[2]} {m[1]}'+b[i][m.end():]
    elif x<.87 and D:                            # inline a single-assignment temp
        i,m=random.choice(D); v=m[4]; A=[k for k,l in enumerate(b) if re.match(r'^\s+%s = .*;$'%re.escape(v),l)]
        if len(A)!=1: return None
        e=re.match(r'^\s+\w+ = (.*);$',b[A[0]])[1]
        if re.search(r'(?<![=!<>])=(?!=)|\+\+|--',e): return None
        k=A[0]; b=sub(b,v,'('+e+')' if ' ' in e else e,k+1); del b[k]; del b[i if i<k else i-1]
    elif x<.94:                                  # extract a temp
        A=[i for i,l in enumerate(b) if ST.match(l) and not DE.match(l) and '=' in l]
        if not A or not D: return None
        i=pick(A); M=[m for m in re.finditer(r'\([^()=]*[^()=]\)|(?<![\w.>&(])[a-z]\w*(?:->\w+)+(?![\w.\[(]|->)',b[i]) if m.start()>b[i].index('=') and not re.match(r'\((?:unsigned |signed )?\w+ ?\**\)',m[0]) and not re.search(r'\w$',b[i][:m.start()])]
        if not M: return None
        m=random.choice(M); nv='tmp%d'%random.randrange(4); ind=re.match(r'\s*',b[i])[0]
        l=b[i][:m.start()]+nv+b[i][m.end():]; b[i:i+1]=[f'{ind}{nv} = {m[0]};',l]
        if not any(n[4]==nv for _,n in D): b.insert(D[0][0],f'{D[0][1][1]}int {nv};')
    else:                                        # short <-> int local
        if not D: return None
        i,m=random.choice(D)
        if m[3] or m[2] not in('int','short','u16','s16','u32','unsigned int'): return None
        b[i]=f"{m[1]}{random.choice(['int','short','u16','u32'])} {m[4]};"
    return b
def mut2(b):                                     # levers found by hand: dead reset, abs(), reuse, chained constant
    b=list(b); D=decls(b); A=[i for i,l in enumerate(b) if ST.match(l) and not DE.match(l)]
    if not A or not D: return None
    i=pick(A); ind=re.match(r'\s*',b[i])[0]; x=random.random(); v=random.choice(D)[1]
    if x<.45:
        if v[3] or sum(bool(re.match(r'^\s+\w+ = 0;$',l)) for l in b)>=NZ+2: return None
        b.insert(i+random.randrange(2),f'{ind}{v[4]} = 0;')
    elif x<.6:
        m=re.match(r'^(\s+\w+ = )([^;]*);$',b[i])
        if not m or (sum('= abs(' in l for l in b)>NA+1 and 'abs(' not in m[2]) or re.match(r'-?\w+$',m[2]): return None
        b[i]=m[2].startswith('abs(') and f'{m[1]}{m[2][4:-1]};' or f'{m[1]}abs({m[2]});'
    elif x<.8:
        Z=[k for k in A if re.match(r'^\s+\w+ = 0;$',b[k])]
        if not Z: return None
        del b[random.choice(Z)]
    else:
        m=re.match(r'^(\s+)([^=;]*(?:->|\.|\])[^=;]*) = (-?\w+);$',b[i])
        if not m or v[3]: return None
        b[i:i+1]=[f'{m[1]}{v[4]} = {m[3]};',f'{m[1]}{m[2]} = {v[4]};']
    return b
mk=lambda b:head+'\n'.join(b)+tail
def minimise(b):
    ch=True
    while ch:
        ch=False
        for t,i1,i2,j1,j2 in reversed(difflib.SequenceMatcher(None,B0,b,autojunk=False).get_opcodes()):
            if t=='equal': continue
            c=b[:j1]+B0[i1:i2]+b[j2:]
            if exact(mk(c)): b=c; ch=True; break
        else:
            for i,m in decls(b):
                c=b[:i]+b[i+1:]
                if not re.search(r'(?<![\w.>])%s\b'%m[4],'\n'.join(c)) and exact(mk(c)): b=c; ch=True; break
    return b
NZ=sum(bool(re.match(r'^\s+\w+ = 0;$',l)) for l in B0); NA=sum('= abs(' in l for l in B0); OFF=len(B0)-len(base[S:E].split('\n'))+(0)
if __name__=='__main__':
    top=score(exs) if exs else 2.5*len(T); cur=B0; cs=score(mk(cur)); best=cs; t0=time.time(); n=0; bb=cur; t_im=t0
    while time.time()-t0<secs:
        c=mut(cur)
        if c is None: continue
        if random.random()<.3: c=mut(c) or c
        n+=1; v=score(mk(c))-.05*max(0,len(c)-len(B0)); tm=hot*(1-((time.time()-t0)%(secs/2+1))/(secs/2+1))+.08
        if v>=cs or random.random()<math.exp((v-cs)/tm):
            cur,cs=c,v
            if v>best: best,bb=v,c; open(f'scratch/nf/{fn}_{seed}.best','w').write(mk(c))
        if cs>=top-1.2 and exact(mk(cur)):
            r=minimise(cur); open(f'scratch/nf/{fn}_{seed}.c','w').write(mk(r))
            print(f'*** {fn} EXACT without fakes, {n} tries {time.time()-t0:.0f}s',flush=True); break
        if cs<best-12: cur,cs=bb,best
    else: print(f'{fn} s{seed}: start {score(mk(B0)):.1f} best {best:.1f} top {top:.1f} n={n}',flush=True)
