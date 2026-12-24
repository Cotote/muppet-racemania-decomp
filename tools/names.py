#!/usr/bin/env python3
"""names.py - readable names for the address symbols. The list is names.txt (address-symbol, name, how sure, source).
  (names_memory.txt and names_fmv.txt: the extra names of the two code files on the disc; used when a path contains ovl_memory /
  ovl_fmv, or when MRM_OVL is set. Both files load at the same address, so the lists have to stay separate.)
  names.py header        write include/names.h, names_memory.h, names_fmv.h (one #define per name: the compiler still sees the address symbols, so the
                         object code, verify.py and the link addresses do not change)
  names.py apply FILE..  use the names in C files (code and comments, not strings)
  names.py expand FILE   print FILE with the address symbols back (the search tools want this form)
Other tools use expand() before looking for `func_XXXXXXXX(` in a source file."""
import os,re,sys
R=os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
def load1(f):
    r=[]
    for l in open(os.path.join(R,f)):
        p=l.split('#')[0].split()
        if len(p)>=2: r.append((p[0],p[1]))
    return r
def ovl_of(path):
    m=re.search(r'ovl_(memory|fmv)',path or ''); return m[1] if m else os.environ.get('MRM_OVL','')
def load(ovl=None):
    if ovl is None: ovl=os.environ.get('MRM_OVL','')
    return load1('names.txt')+(load1('names_%s.txt'%ovl) if ovl else [])
_c={}
def expand(t,ovl=None):
    if ovl is None: ovl=os.environ.get('MRM_OVL','')
    if ovl not in _c: _c[ovl]={n:a for a,n in load(ovl)}
    _e=_c[ovl]
    return re.sub(r'(?<![\w.])(?<!->)[A-Za-z_]\w*',lambda m:_e.get(m[0],m[0]),t)
def apply(t,ovl=None):
    d=dict(load(ovl))
    f=lambda s:re.sub(r'\b(?:func|D)_[0-9A-F]{8}\b',lambda m:d.get(m[0],m[0]),s)
    return ''.join(x if x.startswith('"') else f(x) for x in re.split(r'("(?:[^"\\\n]|\\.)*")',t))
if __name__=='__main__':
    c=sys.argv[1] if len(sys.argv)>1 else ''
    if c=='header':
        for f in ('names','names_memory','names_fmv'):
            L=load1(f+'.txt'); G=f.upper()+'_H'
            o='#ifndef %s\n#define %s\n/* made by tools/names.py from %s.txt - do not edit */\n'%(G,G,f)+''.join('#define %s %s\n'%(n,a) for a,n in L)+'#endif\n'
            open(os.path.join(R,'include/%s.h'%f),'w').write(o); print(f,len(L),'names')
    elif c=='apply':
        for f in sys.argv[2:]:
            t=open(f).read(); u=apply(t,ovl_of(f))
            if u!=t: open(f,'w').write(u)
    elif c=='expand': sys.stdout.write(expand(open(sys.argv[2]).read(),ovl_of(sys.argv[2])))
    else: sys.exit(__doc__)
