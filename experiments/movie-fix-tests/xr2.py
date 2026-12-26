import sys,struct
def load(p):
    b=open(p,'rb').read(); pe=struct.unpack_from('<I',b,60)[0]; n=struct.unpack_from('<H',b,pe+6)[0]; o=pe+24+struct.unpack_from('<H',b,pe+20)[0]
    return b,[(b[o+40*i:o+40*i+8],)+struct.unpack_from('<IIII',b,o+40*i+8) for i in range(n)]
def off(S,r):
    for n,vs,va,rs,ro in S:
        if va<=r<va+rs: return ro+r-va
