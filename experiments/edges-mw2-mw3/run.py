import ctypes as C,struct,sys,random
from pe import *
import edges
K=C.windll.kernel32; K.VirtualAlloc.restype=C.c_void_p; K.VirtualAlloc.argtypes=[C.c_void_p,C.c_size_t,C.c_uint,C.c_uint]; K.VirtualFree.argtypes=[C.c_void_p,C.c_size_t,C.c_uint]
H={'mw2':dict(paint=0x14025bf80,raw=0x1400c9d00,dbg=(0x141a3a920,0x141a3a8e8),white=None),
   'mw3':dict(paint=0x1402b0a70,raw=0x140078740,dbg=(0x142604de0,0x142604da8),white=0x142604f50)}
F=C.c_float; P=C.c_void_p
CB=C.WINFUNCTYPE(None,F,F,F,F,F,F,F,F,P,P)
class Game:
    def __init__(s,g,edited):
        s.g=g; h=H[g]; p,ed=edges.build(g); d=bytearray(p.d)
        if edited:
            for o,a,n in ed: assert d[o:o+len(a)]==a; d[o:o+len(n)]=n
        size=max(x[2]+x[1] for x in p.S)+0x1000
        base=K.VirtualAlloc(p.base,size,0x3000,0x40); assert base==p.base,(C.GetLastError(),base)
        for n,vs,va,rs,ro in p.S: C.memmove(base+va,bytes(d[ro:ro+min(rs,(vs+0xfff)&~0xfff)]),min(rs,(vs+0xfff)&~0xfff))
        s.dv=C.create_string_buffer(64); struct.pack_into('<f',s.dv,16,1.0)
        d0=C.create_string_buffer(64); s.d0=d0
        C.memmove(h['dbg'][0],struct.pack('<Q',C.addressof(d0)),8); C.memmove(h['dbg'][1],struct.pack('<Q',C.addressof(s.dv)),8)
        s.log=[]
        def rec(x,y,w,hh,s0,t0,s1,t1,col,mat):
            nm=C.string_at(C.cast(mat,C.POINTER(P))[0]).decode() if mat else None
            s.log.append((x,y,w,hh,s0,t0,s1,t1,struct.unpack('<4f',C.string_at(col,16)) if col else None,nm))
        s.cb=CB(rec); ad=C.cast(s.cb,P).value
        C.memmove(h['raw'],b'\x48\xb8'+struct.pack('<Q',ad)+b'\xff\xe0',12)
        s.whitemat=s.mat('$white')
        s.setwhite()
        s.place=C.create_string_buffer(0x80); s.size(5120,1440)
        if g=='mw2': s.fn=C.WINFUNCTYPE(None,P,P,P,F,F,F,F,F,F)(h['paint'])
        else: s.fn=C.WINFUNCTYPE(None,P,P,P,P,F,F,F,F,F,F)(h['paint'])
    def setwhite(s):
        import re
        a={'mw2':[0x14024b670,0x140243e30],'mw3':[0x14029a170,0x14028c460]}[s.g]
        p=PE(edges.G[s.g]['exe'])
        for f in a:
            for i in p.dis(f,f+0x30):
                if i.mnemonic=='mov' and 'qword ptr [rip' in i.op_str:
                    t=i.address+i.size+int(i.op_str.split('rip')[1].split(']')[0].replace(' ',''),16)
                    C.memmove(t,struct.pack('<Q',C.addressof(s.whitemat[0])),8); break
    def mat(s,n):
        b=C.create_string_buffer(n.encode()+b'\0'); m=C.create_string_buffer(0x100); struct.pack_into('<QBBBB',m,0,C.addressof(b),0,0,1,1); return m,b
    def size(s,W,Hh):
        k=Hh/480; struct.pack_into('<27f',s.place,0,k,k,W/640,Hh/480,W/640,Hh/480,0,0,W,Hh,0,0,0,0,0,0,W,Hh,0,0,0,0,0,0,W,Hh,(W-640*k)/2)
        s.W,s.H=W,Hh
    def paint(s,rect,al,style,mat,fore=(1,1,1,1),back=(0,0,0,0),border=0,edge=0,flag=0x10000,scale=1.0,alpha=1.0,line=(0,0,0,1)):
        w=C.create_string_buffer(0x100); m=s.mat(mat) if mat else None
        struct.pack_into('<4fBBxx4fBBxx',w,8,*rect,*al,*rect,*al)
        struct.pack_into('<ii',w,0x38,style,border); struct.pack_into('<f',w,0x48,edge); struct.pack_into('<ii',w,0x50,flag,0)
        struct.pack_into('<4f',w,0x58,*fore); struct.pack_into('<4f',w,0x68,*back); struct.pack_into('<4f',w,0x78,*line)
        if m: struct.pack_into('<Q',w,0xa8,C.addressof(m[0]))
        dc=C.create_string_buffer(0x2000); struct.pack_into('<iii',dc,0,0,0,100)
        s.log=[]; 
        a=(scale,alpha,0.05,0.05,1.0,50.0)
        if s.g=='mw2': s.fn(dc,w,s.place,*a)
        else: s.fn(dc,None,w,s.place,*a)
        return s.log
    def free(s): K.VirtualFree(s.base if hasattr(s,'base') else 0x140000000,0,0x8000)
