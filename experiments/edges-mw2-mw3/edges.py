import subprocess,struct,os,sys
from pe import *
AS='C:/msys64/mingw64/bin/as.exe'; OC='C:/msys64/mingw64/bin/objcopy.exe'
T=0x140001000
G={
 'mw2':dict(exe='R:/SteamLibrary/steamapps/common/Call of Duty Modern Warfare 2/iw4sp.exe.bak',pic=0x140243c80,end=0x14025c355,r0=(0x14025c0fc,0x14025c160),r1=(0x14025c1d6,0x14025c265),j3=0x14025c17f,r2=(0x14025c2e1,0x14025c323),cave=(0x14031b1b4,0x14031b200),white=0x140356dc0,col='-0x61',half=0x140385a24,shift="'_2wm'",tiles=''),
 'mw3':dict(exe='R:/SteamLibrary/steamapps/common/Call of Duty Modern Warfare 3/iw5sp.exe.bak',pic=0x14028c2b0,end=0x1402b0e52,r0=(0x1402b0bf7,0x1402b0c5b),r1=(0x1402b0cd1,0x1402b0d60),j3=0x1402b0c7a,r2=(0x1402b0dde,0x1402b0e20),cave=(0x1403e2810,0x1403e2a00),white=0x1404393c0,col='-0x59',half=0x1403e3e68,shift="'kcab'",tiles="'_2wm'"),
}
def four(s): return hex(struct.unpack('<I',s.encode())[0])
def source(g):
    c=dict(G[g]); L=[]
    names={'mw2':four('mw2_'),'mw3':four('back')}
    c['shiftname']=names[g]
    tile=f"cmp eax, {four('mw2_')}\n je SIDES\n" if g=='mw3' else ''
    pieces={
 c['r0'][0]:f'''
 test rax, rax
 jne 1f
 lea rax, [rip+WHITE]
1: movups xmm0, [rax]
 movups [rbp{c['col']}], xmm0
 shufps xmm0, xmm0, 0xff
 jmp R0END
FULL:
 xorps xmm6, xmm6
 xorps xmm7, xmm7
 mov eax, 0x44200000
 movd xmm8, eax
 mov dword ptr [rsp+0x20], 0x43f00000
 push 4
 pop rax
 mov [rsp+0x28], eax
 mov [rsp+0x30], eax
 jmp ONE
SHIFT:
 movss xmm6, [rdi+0x20]
 divss xmm6, [rdi]
 mulss xmm6, [rip+HALF]
 subss xmm6, xmm8
 jmp SIDES
''',
 c['r1'][0]:f'''
 cmp qword ptr [rbx+0xa8], 0
 je END
THREE:
 lea rax, [rbp{c['col']}]
COMMON:
 mov [rsp+0x38], rax
 mov rdx, [rbx+0xa8]
 mov [rsp+0x40], rdx
 movzx ecx, byte ptr [rbx+0x18]
 mov [rsp+0x28], ecx
 movzx ecx, byte ptr [rbx+0x19]
 mov [rsp+0x30], ecx
 movss [rsp+0x20], xmm9
 test rdx, rdx
 je ONE
 movd ecx, xmm8
 cmp ecx, 0x44554000
 jl ONE
 movd eax, xmm9
 cmp eax, 0x43f00000
 jl ONE
 mov rax, [rdx]
 mov eax, [rax]
 cmp eax, {four('whit')}
 je FULL
 cmp eax, {four('gasm')}
 je FULL
 jmp MORE
ONE:
 movaps xmm3, xmm8
 movaps xmm2, xmm7
 movaps xmm1, xmm6
 mov rcx, rdi
 call PIC
 jmp END
''',
 c['r2'][0]:f'''
 lea rax, [rbx+0x68]
 jmp COMMON
MORE:
 cmp eax, {four('hud_')}
 je SIDES
 cmp eax, {four('anim')}
 je SIDES
 cmp eax, {c['shiftname']}
 jne {'TILE' if tile else 'ONE'}
 cmp ecx, 0x447a0000
 jl SHIFT
 jmp SIDES
''',
 c['cave'][0]:f'''
SIDES:
 cmp ecx, 0x447a0000
 jge 1f
 add ecx, 0x81800000
1: movd xmm9, ecx
 or ecx, 0x80000000
 movd xmm1, ecx
 addss xmm1, xmm6
 movaps xmm3, xmm9
 movaps xmm2, xmm7
 mov rcx, rdi
 call PIC
 movaps xmm1, xmm6
 addss xmm1, xmm8
 movaps xmm3, xmm9
 movaps xmm2, xmm7
 mov rcx, rdi
 call PIC
 jmp ONE
{('TILE:'+chr(10)+' '+tile+' jmp ONE') if tile else ''}
''',
 c['j3']:' .byte 0x0f,0x84\n .long THREE-(.+4)\n'}
    marks={c['pic']:'PIC:',c['end']:'END:',c['r0'][1]:'R0END:',c['white']:'WHITE:',c['half']:'HALF:'}
    items=[(a,s,True) for a,s in pieces.items()]+[(a,s,False) for a,s in marks.items()]
    out=['.intel_syntax noprefix','.text']; ends=[]
    for n,(a,s,code) in enumerate(sorted(items)):
        out+= [f'.org {a-T:#x},0xcc',s]
        if code: out.append(f'.globl E{n}\nE{n}:'); ends.append((f'E{n}',a))
    return '\n'.join(out)+'\n',ends
def build(g):
    s,ends=source(g); open(f'{g}.s','w',newline='\n').write(s)
    subprocess.run([AS,'-o',f'{g}.o',f'{g}.s'],check=True); subprocess.run([OC,'-O','binary','-j','.text',f'{g}.o',f'{g}.bin'],check=True)
    b=open(f'{g}.bin','rb').read()
    sy=subprocess.run(['C:/msys64/mingw64/bin/nm.exe',f'{g}.o'],capture_output=True,text=True).stdout.split('\n')
    sy={l.split()[2]:int(l.split()[0],16) for l in sy if len(l.split())==3}
    c=G[g]; lim={c['r0'][0]:c['r0'][1],c['r1'][0]:c['r1'][1],c['r2'][0]:c['r2'][1],c['cave'][0]:c['cave'][1],c['j3']:c['j3']+6}
    p=PE(c['exe']); ed=[]
    for e,a in ends:
        end=sy[e]+T; assert end<=lim[a],(g,hex(a),end-a,lim[a]-a)
        new=b[a-T:end-T]; 
        full=lim[a] if a!=c['cave'][0] else end
        new=new+b'\xcc'*(full-end); o=p.off(a); old=p.d[o:o+len(new)]; ed.append((o,old,new)); print(g,hex(a),'used',end-a,'of',lim[a]-a)
    return p,ed
if __name__=='__main__':
    for g in G:
        p,ed=build(g); d=bytearray(p.d)
        for o,a,n in ed: d[o:o+len(n)]=n; print(f'        "{o:X} {a.hex()} {n.hex()}",')
        open(f'{g}-edges.exe.bin','wb').write(d)
