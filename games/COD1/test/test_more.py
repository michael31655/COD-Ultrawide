# Crosshair, scope, side anchoring, text and the menu DLL. Reference: the STOCK DLL at a 4:3 size of the same height.
#   python test_more.py <stock folder> <build folder> <folder with fontImage_NN.dat>
import os, sys
from emu import *
stock, built, fonts = sys.argv[1:4]; n = bad = 0; DAT = {k: open(os.path.join(fonts, 'fontImage_%d.dat' % k), 'rb').read() for k in (12, 16, 18, 24, 30, 32)}
NAMES = {12: 'fonts/smallFont', 16: 'fonts/normalFont', 18: 'fonts/consoleFont', 24: 'fonts/bigFont', 30: 'fonts/boldFont', 32: 'fonts/extraBigFont'}
def check(what, ok, extra=''):
    global n, bad; n += 1
    if not ok: bad += 1; print('FAIL', what, str(extra)[:300])
def near(a, b, tol=0.03): return len(a) == len(b) and all(abs(x - y) <= tol for x, y in zip(a, b))
def cstr(d, p): b = bytes(d.mu.mem_read(p, 512)); return b[:b.index(0)].decode('latin1')
def pick(font, s):            # the engine's choice as the game's own menu code makes it, written out again
    if font in (2, 3, 5): return {2: 24, 3: 12, 5: 18}[font]
    if s <= .25: return 12
    if font == 4: return 16 if s < .4 else 30
    return 32 if s >= .55 else 24 if s >= .4 else 16
def glyphs(k):
    d = DAT[k]; return [struct.unpack_from('<2i3f2i4fi32s', d, 80 * c) for c in range(256)], struct.unpack_from('<f', d, 80 * 256)[0]
G = {k: glyphs(k) for k in DAT}
def plain(s):
    out = []; k = 0
    while k < len(s):
        if s[k] == '^' and k + 1 < len(s) and s[k + 1].isdigit(): k += 2; continue
        out.append(s[k]); k += 1
    return out
class Game(DLL):
    def __init__(s, path, sym, w, h, ui=False, base=None):
        super().__init__(path, sym, base); s.w, s.h, s.ui = w, h, ui; s.ev = []; s.names = {}
        s.N = dict(pic=0x23, gl=0x33, font=0x36, width=0x37, text=0x39, cur=0x3a, shader=0x1a) if ui else dict(pic=0x4b, gl=0x50, font=0x34, width=0x35, text=0x37, cur=0x38, shader=0x31)
        s.handler = s.engine; s.call(s.exp['dllEntry'], STUB)
        if ui: s.windows(0x4002a040, 0x4002a03c)
        s.gl = s.a(0x401de6cc if ui else 0x300fe900); s.sys = s.r32(s.a(0x40034030 if ui else 0x300657e8))[0]
        s.call(s.sys, s.N['gl'], s.gl)
        s.fi = {k: s.alloc(bytes(20552)) for k in DAT}
        for k in DAT: s.call(s.sys, s.N['font'], s.alloc(NAMES[k].encode() + b'\0'), k, s.fi[k], 0)
        s.ev.clear()
    def engine(s, a):
        c, N = a[0], s.N
        if c == N['gl']: s.w32(a[1] + 0x84, s.w, s.h)
        elif c == N['font']: s.mu.mem_write(a[3], DAT[a[2]])
        elif c == N['shader']: return s.names.setdefault(cstr(s, a[1]), 1000 + len(s.names))
        elif c == N['width']:
            t = plain(cstr(s, a[1])); t = t[:a[4]] if 0 < a[4] < 4096 else t; k = pick(a[2], ff(a[3]) * s.h / 480); return int(sum(G[k][0][ord(x)][4] for x in t) * ff(a[3]) * G[k][1])
        elif c == N['pic']: s.ev.append(('pic', [ff(x) for x in a[1:9]], a[9]))
        elif not s.ui and c == 0x4d: s.ev.append(('rot', [ff(x) for x in a[1:5]], a[5:12]))
        elif not s.ui and c == 0x4e: s.ev.append(('quad', s.rf(a[1], 8), a[3]))
        elif c == N['text']: s.ev.append(('text', a[1:10]))
        elif c == N['cur']: s.ev.append(('cur', a[1:12]))
        return 0
    def go(s, f, *a, **r): s.ev.clear(); s.call(f, *a, **r); return list(s.ev)
OC, OU = os.path.join(stock, 'cgamex86.dll'), os.path.join(stock, 'uix86.dll')
PC, PU = os.path.join(built, 'cgamex86.patched.dll'), os.path.join(built, 'uix86.patched.dll'); SC, SU = PC[:-12] + '.sym', PU[:-12] + '.sym'

def state(d, spread, scope, kind, fovx):
    """A living player with weapon 1. scope: weapon has a scope picture; kind: scope lines."""
    A = d.a; W = d.alloc(bytes(0x400)); h43 = fovx
    import math
    d.wf(A(0x300fe9a0), d.w / 640, d.h / 480); d.w32(A(0x30125724), 0, 0, d.w, d.h)
    wide = d.w * 3 > d.h * 4 and d.sym
    ty = math.tan(math.radians(fovx / 2)) * (.75 if wide else d.h / d.w)          # vertical FOV as scene() leaves it
    d.wf(A(0x30125734), fovx, 2 * math.degrees(math.atan(ty))); d.wf(A(0x30125748), 1, 0, 0, 0, 1, 0, 0, 0, 1)
    d.w32(A(0x30125668), W); d.w32(W, 1); name = d.alloc(b'gfx/x\0')
    for o in (0xe8, 0xec, 0x224): d.w32(W + o, name if (o != 0x224 or scope) else d.alloc(b'\0'))
    d.w32(W + 0xf0, 32, 12, 4); d.w32(W + 0x228, kind); d.wf(W + 0x22c, 225.0, 225.0); d.wf(W + 0x21c, .5, .5); d.wf(W + 0x23c, spread, spread, spread, spread); d.w32(A(0x300ceb8c), d.alloc(struct.pack('<2I', 0, W))); d.wf(W + 0x264, 0.0)
    d.w32(A(0x300d9420 + 0x19c), 501, 502, 503); d.w32(A(0x301016d0), 600, 601, 602)
    d.w32(A(0x3011e0b0), 0); d.w32(A(0x3011e124), 0); d.w32(A(0x3011e0c0), 0); d.w32(A(0x3011e42c), 0); d.w32(A(0x301029ac), 1); d.w32(A(0x301e832c), 0); d.w32(A(0x3011e158), 0)
    d.wf(A(0x30104c88), 1.0); d.w32(A(0x3010510c), 0); d.wf(A(0x3011e15c), 1.0 if scope else 0.0); d.w32(A(0x30125610), 0); d.wf(A(0x30108828), .1)
    d.w32(A(0x3010b8a8), d.alloc(bytes(64))); d.w32(A(0x3010a20c), 1)
def larger(h, *sizes):         # crosshair pictures look as they did at 1024x768; near a whole number, exactly that
    s = h / 768; s = round(s) if abs(s - round(s)) < .2 else s
    return [int(v * max(s, 1) + .5) for v in sizes]
for w, h in ((1920, 1080), (2560, 1080), (3440, 1440), (5120, 1440), (3840, 1080), (7680, 2160), (2560, 720), (1720, 720)):
  for base in (None, 0x20000000):
    tag = '%dx%d%s' % (w, h, ' moved' if base else ''); w43 = h * 4 // 3; pad = (w - w43) / 2; k = w / w43
    P = Game(PC, SC, w, h, base=base); O = Game(OC, None, w43, h)
    # crosshair with several spreads, and the 'bars' form, against stock at 4:3
    for label, spread, bars in (('crosshair', 2.0, 0), ('crosshair wide', 6.0, 0), ('bars', 1.0, 1)):
        ev = []
        for d in (P, O):
            state(d, spread, False, 0, 80.0)
            if bars: d.w32(d.a(0x3011e124), 0x20000)
            W = d.r32(d.a(0x30125668))[0]
            if d is O: d.w32(W + 0xf0, *larger(h, 32, 12))
            ev.append(d.go(d.sym['crosshair'] if d is P else 0x3000ff00))
        p, o = ev; check(tag + ' %s drawn' % label, len(o) >= (2 if bars else 4) and len(p) == len(o), (p, o))
        check(tag + ' weapon data put back', P.r32(P.r32(P.a(0x30125668))[0] + 0xf0, 3) == (32, 12, 4))
        for a, b in zip(p, o): check(tag + ' ' + label, a[0] == b[0] and near(a[1][:4], [b[1][0] + pad] + list(b[1][1:4])), (a, b))
        check(tag + ' scale put back', near(P.rf(P.a(0x300fe9a0)), [w / 640]))
    # a mounted gun, with its own weapon data and with the same as the gun in hand
    for own in (True, False):
        ev = []
        for d in (P, O):
            state(d, 2.0, False, 0, 80.0); W = d.r32(d.a(0x30125668))[0]
            T = d.alloc(bytes(d.mu.mem_read(W, 0x400))) if own else W
            if own: d.w32(T + 0xf0, 20, 10)
            if d is O: d.w32(T + 0xf0, *larger(h, *((20, 10) if own else (32, 12))))
            d.w32(d.a(0x300ceb8c), d.alloc(struct.pack('<3I', 0, W, T))); d.w32(d.a(0x3011e124), 0x4000); d.w32(d.a(0x3011e414), 70); d.w32(d.a(0x3012adc0) + 70 * 0x178, 0x02000000)
            ev.append((d.go(d.sym['crosshair'] if d is P else 0x3000ff00), d.r32(T + 0xf0, 2)))
            d.w32(d.a(0x3011e124), 0); d.w32(d.a(0x3011e414), 0x7ff)
        (p, kept), (o, _) = ev; check(tag + ' mounted gun drawn', len(o) == len(p) >= 1 and kept == ((20, 10) if own else (32, 12)), (p, o, kept))
        for a, b in zip(p, o): check(tag + ' mounted gun', near(a[1][:4], [b[1][0] + pad] + list(b[1][1:4])), (a, b))
    # scope: circle as in 4:3, sides filled to the real screen edges, lines the same
    for kind in range(5):
        ev = []
        for d in (P, O): state(d, 0.0, True, kind, 15.0); ev.append(d.go(d.sym['crosshair'] if d is P else 0x3000ff00))
        p, o = ev; cp = [e for e in p if e[0] == 'pic' and e[2] == 503]; co = [e for e in o if e[0] == 'pic' and e[2] == 503]
        check(tag + ' scope circle', len(co) >= 4 and all(near(a[1][:4], [b[1][0] + pad] + b[1][1:4]) for a, b in zip(cp[:4], co[:4])), (cp, co))
        check(tag + ' scope covers both edges', min(e[1][0] for e in cp) <= 0.01 and abs(max(e[1][0] + e[1][2] for e in cp) - w) < .05, cp)
        spans = sorted((e[1][0], e[1][0] + e[1][2]) for e in cp if e[1][3] > 0); check(tag + ' scope has no gap', all(any(a <= x <= b for a, b in spans) for x in range(0, w, 7)), spans)
        lp = [e for e in p if not (e[0] == 'pic' and e[2] == 503)]; lo = [e for e in o if not (e[0] == 'pic' and e[2] == 503)]
        check(tag + ' scope lines %d' % kind, len(lp) == len(lo) and all(near(a[1][:4], [b[1][0] + pad] + list(b[1][1:4])) for a, b in zip(lp, lo)), (lp, lo))
    # side anchoring: which way each HUD item goes. A stand-in for the item drawer asks for one picture.
    stub = P.a(0x3001e030); keep = bytes(P.mu.mem_read(stub, 64)); pic = P.alloc(b''.join(struct.pack('<f', v) for v in (0, 0, 0, 0)))
    code = b''.join(b'\x68' + struct.pack('<I', v) for v in (7, fi(1.), fi(1.), 0, 0, fi(48.), fi(64.), fi(100.), fi(200.), 0x4b)) + b'\xff\x15' + struct.pack('<I', P.a(0x300657e8)) + b'\x83\xc4\x28\xc3'
    P.mu.mem_write(stub, code)
    for item in range(4, 94):
        e = P.go(P.sym['owner_draw'], 0, 0, 0, 0, 0, 0, item, 0, 0, 0, 0, 0, 0, 0, 0)[0]
        side = -1 if item in (20, 84, 85, 86, 87, 88, 89, 90, 91) else 1 if item in (5, 6, 19, 70, 79, 80, 81, 82, 83, 93) else 0
        check(tag + ' item %d side' % item, near(e[1][:4], [200 / k + pad + side * pad, 100, 64 / k, 48]), e)
    e = P.go(P.sys, 0x4b, 200., 100., 64., 48., 0., 0., 1., 1., 7)[0]; check(tag + ' side shift ends', near(e[1][:4], [200 / k + pad, 100, 64 / k, 48]))
    P.mu.mem_write(stub, keep)
    # text: every glyph where the engine would put it on a 4:3 screen of the same height
    U = Game(PU, SU, w, h, True, 0x30000000 if base else None)
    for d, nm in ((P, 'cg'), (U, 'ui')):
        col = d.alloc(struct.pack('<4f', 1, .5, .25, 1))
        for font, scale, s in ((0, .3, 'Hold [ F ] to use'), (1, .2, 'M1 Garand'), (2, .5, '8 / 120'), (3, .25, 'Thompson'), (4, .3, 'Options'), (4, .5, 'New Game'), (5, .3, 'console'), (0, .5, 'Big'), (0, .6, 'Mission ^1failed^7!'), (0, .25, '\xc4rger \xe9t\xe9')):
            for limit in (0, 4):
                g, gs = G[pick(font, scale * h / 480)]; u = scale * gs * h / 480; x = 100 * h / 480 + pad; y = 200 * h / 480; want = []
                for c in plain(s)[:limit or None]:
                    q = g[ord(c)]
                    if q[5] > 0 and q[6] > 0 and c != ' ': want.append([x + q[3] * u, y - q[2] * u, q[5] * u, q[6] * u, *q[7:11]])
                    x += q[4] * u
                e = d.go(d.sys, d.N['text'], 100., 200., font, scale, col, d.alloc(s.encode('latin1') + b'\0'), 0., limit, 0); got = [i[1] for i in e if i[0] == 'pic']
                check('%s %s text %r/%d' % (tag, nm, s, limit), len(e) == len(got) == len(want) and all(near(a, b, .05) for a, b in zip(got, want)), (e[:2], want[:2]))
                known = {v: a for a, v in d.names.items()}
                check('%s %s glyph image' % (tag, nm), all(i[2] in known or i[2] == g[ord(plain(s)[0])][11] for i in e), [i[2] for i in e])
        e = d.go(d.sys, d.N['text'], 100., 200., 5, .3, col, d.alloc(b'MMMM\0'), 8., 0, 0); gx = [i[1][0] for i in e if i[0] == 'pic']
        check(tag + ' fixed-width debug text', len(gx) == 4 and all(abs(b - a - 8 * h / 480) < .05 for a, b in zip(gx, gx[1:])), e)
        line = d.alloc(b'two\nlines\0'); e = d.go(d.sys, d.N['text'], 1., 2., 0, .3, col, line, 0., 0, 0); check(tag + ' control characters go to the engine', [i[0] for i in e] == ['text'])
        e = d.go(d.sys, d.N['cur'], 100., 200., 0, .3, col, d.alloc(b'abc\0'), 3, ord('_'), 0, 0, 1); check(tag + ' edit field', [i[0] for i in e] == ['pic'] * 4, e)
    # menus through the menu DLL's own drawing functions
    U.wf(U.a(0x401c045c), h / 480, w / 640)
    for r in ((0, 0, 640, 320), (0, 320, 640, 160)):
        e = U.go(U.a(0x40018370), r[0] * w / 640, r[1] * h / 480, r[2] * w / 640, r[3] * h / 480, 0., 0., 1., 1., 9); u = h / 480
        want = [[0, r[1] * u, pad, r[3] * u], [w - pad, r[1] * u, pad, r[3] * u], [pad, r[1] * u, w - 2 * pad, r[3] * u]]; e = [i for i in e if i[0] == 'pic']; check(tag + ' menu background', len(e) == 3 and all(near(a[1][:4], b) for a, b in zip(e, want)), e)
    e = U.go(U.a(0x40018370), 100. * w / 640, 50. * h / 480, 200. * w / 640, 20. * h / 480, 0., 0., 1., 1., 9); check(tag + ' menu picture', near(e[0][1][:4], [pad + 100 * h / 480, 50 * h / 480, 200 * h / 480, 20 * h / 480]), e)
# not wider than 4:3: both DLLs must send exactly what stock sends
for w, h in ((640, 480), (1280, 1024), (1600, 1200)):
    for p, o, sy, ui in ((PC, OC, SC, False), (PU, OU, SU, True)):
        a, b = Game(p, sy, w, h, ui), Game(o, None, w, h, ui); r = []
        for d in (a, b):
            t = d.alloc(b'Hello\0'); c = d.alloc(bytes(16)); f = d.sys if d is a else STUB; one = d.go(f, d.N['pic'], 10., 20., 30., 40., 0., 0., 1., 1., 7) + d.go(f, d.N['text'], 1., 2., 0, .3, c, t, 0., 0, 0) + d.go(f, d.N['cur'], 1., 2., 0, .3, c, t, 0, 95, 0, 0, 1)
            if not ui:
                for kind in (0, 2): state(d, 2.0, kind > 0, kind, 80.0); one += d.go(d.sym['crosshair'] if d is a else 0x3000ff00)
            r.append(one)
        check('%dx%d %s same as stock' % (w, h, 'ui' if ui else 'cg'), r[0] == r[1] and len(r[0]) >= 3, r)
print(n, 'checks,', bad, 'failed'); sys.exit(bad > 0)
