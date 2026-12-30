import struct,re,sys,capstone,bisect
class PE:
    def __init__(s,p):
        d=s.d=open(p,'rb').read(); pe=struct.unpack_from('<I',d,60)[0]; n=struct.unpack_from('<H',d,pe+6)[0]; so=struct.unpack_from('<H',d,pe+20)[0]; o=pe+24
        s.base=struct.unpack_from('<Q',d,o+24)[0]; s.S=[struct.unpack_from('<8sIIII',d,o+so+i*40) for i in range(n)]
        s.pd=[x for x in s.S if x[0].startswith(b'.pdata')][0]
        s.fn=[]
        for i in range(0,s.pd[1]//12*12,12):
            a,b,c=struct.unpack_from('<3I',d,s.pd[4]+i)
            if a: s.fn.append((a+s.base,b+s.base))
        s.fn.sort(); s.st=[a for a,b in s.fn]
        s.md=capstone.Cs(capstone.CS_ARCH_X86,capstone.CS_MODE_64); s.md.detail=False
    def off(s,va):
        r=va-s.base
        for x in s.S:
            if x[2]<=r<x[2]+x[3]: return r-x[2]+x[4]
    def va(s,off):
        for x in s.S:
            if x[4]<=off<x[4]+x[3]: return off-x[4]+x[2]+s.base
    def find(s,b): return [s.va(m.start()) for m in re.finditer(re.escape(b),s.d) if s.va(m.start())]
    def func(s,va):
        i=bisect.bisect_right(s.st,va)-1; return s.fn[i]
    def dis(s,a,b):
        return list(s.md.disasm(s.d[s.off(a):s.off(a)+b-a],a))
    def refs(s,targets):
        t=[x for x in s.S if x[0].startswith(b'.text')][0]; d=s.d; out=[]
        import numpy as np
        tv=set(targets)
        for k in range(4):
            a=np.frombuffer(d,'<i4',offset=t[4]+k,count=(t[1]-k)//4)
            pos=np.arange(len(a),dtype=np.int64)*4+k+t[2]+s.base
            for extra in(4,5,8):
                m=np.isin(pos+extra+a,np.array(list(tv),dtype=np.int64))
                for p,v in zip(pos[m],a[m]): out.append((int(p),int(p)+extra+int(v)))
        return sorted(out)
    def show(s,a,b=None):
        if b is None: a,b=s.func(a)
        for i in s.dis(a,b): print(f'{i.address:x} {i.mnemonic} {i.op_str}')
def callers(p,a):
    t=[x for x in p.S if x[0].startswith(b'.text')][0]; text=p.d[t[4]:t[4]+t[1]]; out=[]
    for m in re.finditer(rb'[\xe8\xe9]',text):
        i=m.start()
        if i+5<=len(text) and i+5+struct.unpack_from('<i',text,i+1)[0]+t[2]+p.base==a: out.append(i+t[2]+p.base)
    return out
def show(p,a,b,raw=True):
  for i in p.dis(a,b):
    t=''
    if 'rip' in i.op_str: t='-> %x'%(i.address+i.size+int(i.op_str.split('rip')[1].split(']')[0].replace(' ',''),16))
    print('%x'%i.address,(i.bytes.hex() if raw else ''),i.mnemonic,i.op_str,t)
