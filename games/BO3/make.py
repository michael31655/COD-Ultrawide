# Makes shaders.h, exports.h, stubs.s and d3d11.def for build.ps1.
import ctypes as C, sys, os
out, names = sys.argv[1], [n for n in open(sys.argv[2]).read().split()]
d = C.WinDLL('d3dcompiler_47.dll')
class Blob(C.Structure): pass
def compile(src, entry, target):
    b, e = C.c_void_p(), C.c_void_p()
    h = d.D3DCompile(src, C.c_size_t(len(src)), None, None, None, entry, target, 0x8000, 0, C.byref(b), C.byref(e))
    vt = lambda p, i, r: C.WINFUNCTYPE(r, C.c_void_p)(C.cast(C.cast(p, C.POINTER(C.c_void_p))[0], C.POINTER(C.c_void_p))[i])(p)
    if h & 0x80000000: raise SystemExit(C.string_at(vt(e, 3, C.c_void_p)).decode())
    return C.string_at(vt(b, 3, C.c_void_p), vt(b, 4, C.c_size_t))
src = b'''struct V { float4 p : SV_Position; float2 u : TEXCOORD; };
V vs(uint i : SV_VertexID) { V o; o.u = float2((i << 1) & 2, i & 2); o.p = float4(o.u * float2(2, -2) + float2(-1, 1), 0, 1); return o; }
// A white arrow with a black edge, tip at the top left.
bool arrow(float2 p, float e) { return p.x >= e && p.x <= p.y - e * 1.6 && p.y <= 0.96 - 0.42 * p.x - e * 1.2; }
float4 ps(V v) : SV_Target { if (!arrow(v.u, 0)) discard; return arrow(v.u, 0.07) ? float4(1, 1, 1, 1) : float4(0, 0, 0, 1); }'''
arr = lambda n, b: 'static const unsigned char %s[] = {%s};\n' % (n, ','.join(map(str, b)))
box = b'struct V { float4 p : SV_Position; float2 u : TEXCOORD; }; Texture2D t : register(t0); SamplerState s : register(s0); V vs(uint i : SV_VertexID) { V o; o.u = float2((i << 1) & 2, i & 2); o.p = float4(o.u * float2(2, -2) + float2(-1, 1), 0, 1); return o; } float4 ps(V v) : SV_Target { return float4(t.SampleLevel(s, v.u, 0).rgb, 1); }'
open(os.path.join(out, 'shaders.h'), 'w').write(arr('vs_code', compile(src, b'vs', b'vs_5_0')) + arr('ps_code', compile(src, b'ps', b'ps_5_0')) + arr('box_vs', compile(box, b'vs', b'vs_5_0')) + arr('box_ps', compile(box, b'ps', b'ps_5_0')))
sprites = b'''struct S { uint4 m, t; }; StructuredBuffer<S> from : register(t127); RWStructuredBuffer<S> to : register(u0); cbuffer P : register(b1) { float4 a[189]; } cbuffer K : register(b13) { float4 k; }
// a[44].xy is the size of the picture in pixels, where the game's own shader looks it up. See sprites.h.
[numthreads(64, 1, 1)] void cs(uint3 i : SV_DispatchThreadID) { S s = from[i.x]; float4 m = asfloat(s.m); float2 away = a[44].xy * .5 * (1 - k.xy); s.m = asuint(m * k.xyxy); s.t.xy = asuint(asfloat(s.t.xy) + float2(dot(m.xy, away), dot(m.zw, away))); to[i.x] = s; }'''
open(os.path.join(out, 'shaders.h'), 'a').write(arr('sprite_code', compile(sprites, b'cs', b'cs_5_0')))
white = b'float4 ps() : SV_Target { return float4(1,1,1,1); }'; black = b'float4 ps() : SV_Target { return float4(0,0,0.5,1); }'
half = b'float4 ps(float4 p : SV_Position) : SV_Target { return p.x < 320 ? float4(1,1,1,1) : float4(0,0,0.5,1); }'
hud = b'cbuffer C : register(b1) { float4 a[189]; }; float4 vs(float4 p : POSITION) : SV_Position { return p.x * a[8] + p.y * a[9] + a[11]; }'
open(os.path.join(out, 'test_shaders.h'), 'w').write(arr('white_code', compile(white, b'ps', b'ps_5_0')) + arr('black_code', compile(black, b'ps', b'ps_5_0')) + arr('half_code', compile(half, b'ps', b'ps_5_0')) + arr('hud_code', compile(hud, b'vs', b'vs_5_0')))
own = {'D3D11CreateDevice', 'D3D11CreateDeviceAndSwapChain'}; rest = [n for n in names if n not in own]
open(os.path.join(out, 'exports.h'), 'w').write('#define EXPORT_COUNT %d\nstatic const char *const export_names[] = {%s};\n' % (len(rest), ','.join('"%s"' % n for n in rest)))
s = '.text\n'
for i, n in enumerate(rest):
    s += f'.globl fwd_{i}\nfwd_{i}:\n movq targets+{8*i}(%rip), %rax\n testq %rax, %rax\n jz 1f\n jmp *%rax\n1: movl ${i}, %eax\n jmp slow\n'
s += '''slow:
 pushq %rcx
 pushq %rdx
 pushq %r8
 pushq %r9
 subq $104, %rsp
 movups %xmm0, 32(%rsp)
 movups %xmm1, 48(%rsp)
 movups %xmm2, 64(%rsp)
 movups %xmm3, 80(%rsp)
 movl %eax, %ecx
 call resolve
 movups 32(%rsp), %xmm0
 movups 48(%rsp), %xmm1
 movups 64(%rsp), %xmm2
 movups 80(%rsp), %xmm3
 addq $104, %rsp
 popq %r9
 popq %r8
 popq %rdx
 popq %rcx
 testq %rax, %rax
 jz 2f
 jmp *%rax
2: movl $0x80004005, %eax
 ret
'''
# Context methods we do not record: jump to the entry that is current in the original table, kept just before ours.
s += ''.join(f'ctx_{i}:\n movq (%rcx), %rax\n movq -8(%rax), %rax\n jmp *{8*i}(%rax)\n' for i in range(256))
s += '.section .rdata,"dr"\n.globl ctx_thunks\n.balign 8\nctx_thunks:\n' + ''.join(f' .quad ctx_{i}\n' for i in range(256))
open(os.path.join(out, 'stubs.s'), 'w').write(s)
open(os.path.join(out, 'd3d11.def'), 'w').write('LIBRARY d3d11.dll\nEXPORTS\n' + ''.join(' %s = layer_%s\n' % (n, n) for n in names if n in own) + ''.join(' %s = fwd_%d\n' % (n, i) for i, n in enumerate(rest)))
