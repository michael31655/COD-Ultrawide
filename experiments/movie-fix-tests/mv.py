# builds the movie edits and runs the two edited functions on copies in memory, against made-up screen sizes
import sys; sys.path.insert(0,sys.argv[1])
import struct,ctypes as C
from capstone import *
from xr2 import load,off
R=r'R:\SteamLibrary\steamapps\common\\'
P={'MW2':R+r'Call of Duty Modern Warfare 2\iw4sp.exe','MW3':R+r'Call of Duty Modern Warfare 3\iw5sp.exe'}
B=0x140000000
def d(va_end,t): return struct.pack('<i',t-va_end).hex()
W2,H2,X2=0x144113728,0x14411372c,0x144113740
W3,H3,X3=0x141888678,0x14188867c,0x1418886a0
E={'MW2':[(0xb867,'8b05'+d(0x14000b86d,H2)),(0xb88c,'8b05'+d(0x14000b892,W2)),
 (0xb8a9,'f30f5905'+d(0x14000b8b1,0x140367bd0)),(0xb8bc,'f30f5e05'+d(0x14000b8c4,X2)),
 (0xb966,'f3440f11421c'),(0xb96c,'f30f117218'),(0xba2e,'f30f117a10'),(0xba33,'f3440f11421c'),(0xba39,'f30f117218'),(0xba3e,'897a14'),
 (0xbb0e,'f30f117210'),(0xbb13,'f3440f11421c'),(0xbb19,'f3440f114a18'),(0xbb1f,'897a14')],
'MW3':[(0x1a16fb,'8b05'+d(0x1401a1701,H3)),(0x1a1735,'8b05'+d(0x1401a173b,W3)),
 (0x1a176d,'f30f5905'+d(0x1401a1775,0x1403f7ec8)),(0x1a178e,'f30f5e05'+d(0x1401a1796,X3)),
 (0x1a1775,'410f28da'),(0x1a17c2,'410f28d1'),(0x1a17dc,'410f28d1'),(0x1a17e5,'410f28da'),(0x1a17ee,'0f57c9'),(0x1a17ff,'0f28c6'),
 (0x1a181e,'410f28d3'),(0x1a1827,'410f28da'),(0x1a1832,'410f28c1'),(0x1a183b,'0f57c9')]}
k=C.windll.kernel32; k.VirtualAlloc.restype=C.c_void_p; k.VirtualAlloc.argtypes=[C.c_void_p,C.c_size_t,C.c_uint,C.c_uint]
def run(g,edited,W,H,X):
    b,S=load(P[g]); pe=struct.unpack_from('<I',b,60)[0]; size=struct.unpack_from('<I',b,pe+80)[0]
    m=k.VirtualAlloc(None,size,0x3000,0x40); assert m
    for n,vs,va,rs,ro in S[:2]: C.memmove(m+va,b[ro:ro+rs],rs)
    w=lambda r,x:C.memmove(m+r,x,len(x)); q=lambda r,v:w(r,struct.pack('<Q',v))
    if edited:
        for r,h in E[g]: w(r,bytes.fromhex(h))
    a=(W2,H2,X2) if g=='MW2' else (W3,H3,X3)
    w(a[0]-B,struct.pack('<I',W)); w(a[1]-B,struct.pack('<I',H)); w(a[2]-B,struct.pack('<f',X))
    buf=C.create_string_buffer(65536); p=C.addressof(buf)
    if g=='MW3':
        cur=C.c_uint64(p)
        w(0x1d2090,b'\x48\xb8'+struct.pack('<Q',C.addressof(cur))+bytes.fromhex('4c8b10f3410f1102f3410f114a04f3410f115208f3410f115a0c4983c2104c8910c3'))
        fn=0x1a16f0
    else:
        mat=C.create_string_buffer(4096); M=C.addressof(mat)
        struct.pack_into('<Q',mat,0x58,M+512); struct.pack_into('<Q',mat,512+0x10,M+1024)
        for r in (0xb860+0x4109ff0,0xb89e+0x4109fba,0xb99b+0x4109ebd,0xb9a6+0x4109eaa,0xba7d+0x4109ecb,0xba84+0x4109dcc): q(r,M)
        st=C.create_string_buffer(struct.pack('<QQQQ',p,0,65536,0)); q(0xb917+0x4584199,C.addressof(st)); q(0xb91e+0x458414a,0x2000)
        w(0x124a0,b'\xc3'); fn=0xb830
    C.CFUNCTYPE(None,C.c_int,C.c_float)(m+fn)(1,1.0)
    return [tuple(round(v,1) for v in struct.unpack_from('<4f',buf,i*(16 if g=='MW3' else 0x38)+(0 if g=='MW3' else 0x10))) for i in range(3)]
if __name__=='__main__':
    for g in E:
        b,S=load(P[g]); md=Cs(CS_ARCH_X86,CS_MODE_64)
        for r,h in E[g]:
            o=off(S,r); n=bytes.fromhex(h); i=next(md.disasm(b[o:o+16],B+r)); assert i.size==len(n)
            j=next(md.disasm(n,B+r)); assert j.size==len(n)
            print('        "%X %s %s",'%(o,b[o:o+len(n)].hex(),h), '//',j.mnemonic,j.op_str)
        for W,H in ((5120,1440),(3440,1440),(2560,1440)): print(g,W,H,'before',run(g,0,W,H,1.0),'after',run(g,1,W,H,1.0))
