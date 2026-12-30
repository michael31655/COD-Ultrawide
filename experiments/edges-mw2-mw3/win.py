import struct,sys,re
def windows(o,a,b):
    for p in range(a,b):
        x=struct.unpack_from('<4f',o,p+8); y=struct.unpack_from('<4f',o,p+28)
        if o[p+8:p+24]!=o[p+28:p+44]: continue
        if not(all(abs(v)<6000 for v in x) and (0.5<abs(x[2])<6000) and (0.5<abs(x[3])<6000)): continue
        if o[p+24]>7 or o[p+25]>7 or o[p+26:p+28]!=b'\0\0' or o[p+46:p+48]!=b'\0\0': continue
        st,bo,ow,fl=struct.unpack_from('<4i',o,p+56)
        if not(0<=st<12 and 0<=bo<8): continue
        fore=struct.unpack_from('<4f',o,p+88)
        if not all(0<=v<=1 for v in fore): continue
        yield p,x,(o[p+24],o[p+25]),(o[p+44],o[p+45]),st,bo,ow,struct.unpack_from('<f',o,p+72)[0],tuple(round(v,3) for v in fore),tuple(round(v,3) for v in struct.unpack_from('<4f',o,p+104))
if __name__=='__main__':
    o=open(sys.argv[1],'rb').read(); a=int(sys.argv[2],16); b=a+int(sys.argv[3],0)
    for w in windows(o,a,b):
        n=[t.decode() for t in re.findall(rb'[\w$/~&.,-]{5,}',o[w[0]+0xa0:w[0]+0x600])][:3]
        print(hex(w[0]),*w[1:],n)
