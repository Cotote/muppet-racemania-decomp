#!/usr/bin/env python3
"""rnc_check.py [N] - run the game's func_800203F0 in an emulator (pip install unicorn) on N random packed streams and compare
with docs/rnc2_unpack.c."""
import os,sys,random,subprocess,ctypes,struct
from unicorn import *; from unicorn.mips_const import *
R=os.path.dirname(os.path.dirname(os.path.abspath(__file__))); os.chdir(R)
subprocess.run(['gcc','-shared','-fPIC','-O1','-o','/tmp/rnc2.so','docs/rnc2_unpack.c'],check=True); L=ctypes.CDLL('/tmp/rnc2.so')
exe=open('SLUS_012.37','rb').read()[0x800:]
def bitsrc():                        # random valid stream: bits and bytes interleaved the way the unpacker reads them
    out=bytearray(); st={'pos':None,'n':8}
    def bit(b):
        if st['n']==8: st['pos']=len(out); out.append(0); st['n']=0
        out[st['pos']]|=b<<(7-st['n']); st['n']+=1
    # the reader fetches the next bit byte only when it needs a bit, so this order matches
    return out,bit
def make(rng):
    out,bit=bitsrc(); bit(0); bit(0); n=0
    def dist(maxd):
        o=rng.randrange(min(maxd,rng.choice((1,2,40,256,1024,4096)))); h=o>>8
        if h==0: bit(0)
        elif h==1: bit(1);bit(1);bit(0)
        elif h in(2,3): bit(1);bit(0);bit(0);bit(h&1)
        elif h in(4,5): bit(1);bit(0);bit(1);bit(h&1);bit(1)
        elif h in(6,7): bit(1);bit(1);bit(1);bit(h&1);bit(1)
        else:
            q=h>>1; bit(1);bit((q>>1)&1);bit(1);bit(q&1);bit(0);bit(h&1)
        out.append(o&255)
    for _ in range(rng.randrange(1,400)):
        k=rng.random()
        if n<1 or k<.4: bit(0); out.append(rng.randrange(256)); n+=1
        elif k<.5: 
            for b in (1,0,1,1,1): bit(b)
            c=rng.randrange(16)
            for s in (3,2,1,0): bit(c>>s&1)
            for _ in range(12+4*c): out.append(rng.randrange(256))
            n+=12+4*c
        elif k<.6: bit(1);bit(1);bit(0); out.append(rng.randrange(min(n,256))); n+=2
        elif k<.7: bit(1);bit(1);bit(1);bit(0); dist(n); n+=3
        elif k<.9:
            l=rng.choice((4,5,6,7,8)); bit(1);bit(0)
            for b in {4:(0,0),5:(1,0),6:(0,1,0),7:(0,1,1),8:(1,1,0)}[l]: bit(b)
            dist(n); n+=l
        else:
            c=rng.randrange(1,256); bit(1);bit(1);bit(1);bit(1); out.append(c); dist(n); n+=c+8
        if rng.random()<.02: [bit(1) for _ in range(4)]; out.append(0); bit(1)
    [bit(1) for _ in range(4)]; out.append(0); bit(0)
    return struct.pack('>II',n,len(out))+b'\0'*6+bytes(out),n
def game(p,n):
    u=Uc(UC_ARCH_MIPS,UC_MODE_MIPS32|UC_MODE_LITTLE_ENDIAN); u.mem_map(0x0,0x800000)
    u.mem_write(0x10000,exe[:0x100000]); u.mem_write(0x400000,p)
    for r,v in ((UC_MIPS_REG_A0,0x80400000),(UC_MIPS_REG_A1,0x80500000),(UC_MIPS_REG_SP,0x807F0000),(UC_MIPS_REG_RA,0x80600000)): u.reg_write(r,v)
    u.emu_start(0x800203F0,0x80600000,count=30000000); assert u.reg_read(UC_MIPS_REG_PC)&0xffffffff==0x80600000
    return bytes(u.mem_read(0x500000,n+64))
N=int(sys.argv[1]) if len(sys.argv)>1 else 200; tot=0
for i in range(N):
    p,n=make(random.Random(i)); d=ctypes.create_string_buffer(n+4096); base=ctypes.addressof(d)
    m=L.rnc2_unpack(p+b'\0'*16,ctypes.c_void_p(base)); g=game(p,n)
    if m!=n or d.raw[:n]!=g[:n] or any(g[n:]): sys.exit('DIFFERENT on stream %d (sizes %d %d)'%(i,m,n))
    tot+=n
print('same output on %d random streams, %d bytes'%(N,tot))
