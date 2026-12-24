"""grid.py - helper for trying many wordings of a few spots in one file.
  from grid import *;  run('800259DC', [(old, [new1, new2, ...]), ...], fn='func_80025A34')
Every group's first choice is the text as it stands; all combinations are compiled and the closest are listed."""
import re,subprocess,os,itertools,sys,hashlib
from concurrent.futures import ThreadPoolExecutor
os.chdir(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
NUM=itertools.count()
def check(t,fn,size=None):
    p='/tmp/gr_%s_%d.c'%(hashlib.md5(t.encode()).hexdigest()[:12],next(NUM)); open(p,'w').write(t); a=['--size',hex(size)] if size else []
    m=re.search(r'verify-rodata: (0x\w+)',t); a+=['--rodata',m[1]] if m else []
    m=re.search(r'verify-sdata: (0x\w+)',t); a+=['--sdata',m[1]] if m else []
    o=subprocess.run(['python3','tools/verify.py',p,fn,'-G8','--asG','0']+a,capture_output=True,text=True); os.remove(p); l=(o.stdout+o.stderr).strip()
    m=re.search(r'(\d+) words',l); return 0 if l.startswith('EXACT') else int(m[1]) if m else 9999, l.split('\n')[0][:110] if not l.startswith('Trace') else l[-150:]
def run(f,groups,fn=None,size=None,show=12,out=None,src=None,limit=None,quiet=0):
    s=src or open(f'src/matched/func_{f}.c').read(); fn=fn or 'func_'+f; J=[]
    for g in groups: assert g[0] in s,g[0]
    for c in itertools.islice(itertools.product(*[range(len(n)+1) for _,n in groups]),limit):
        t=s
        for (o,n),k in zip(groups,c):
            if k: t=t.replace(o,n[k-1])
        J.append((c,t))
    with ThreadPoolExecutor(2) as ex: R=sorted(((*check_,c,t) for check_,(c,t) in zip(ex.map(lambda j:check(j[1],fn,size),J),J)),key=lambda r:r[0])
    if not quiet:
        print(f,len(R),'tried,',sum(r[0]==0 for r in R),'exact')
        for r in R[:show]: print('  ',r[0],r[2],r[1] if r[0] else '')
    return R
