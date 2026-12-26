"""Runs drawing functions of the stock and the patched DLLs in an emulator and compares every engine call.
Usage: test_draw.py <folder with the stock DLLs> <folder with the patched DLLs and .sym files> <folder with fontimage_NN.dat>
The reference is the stock DLL on a 4:3 screen of the same height: the patched DLL must give the same
picture, moved sideways as a whole. Text is worked out here from the font files. No game program is started."""
import math, struct, sys
from emu import *

STOCK, PATCHED, FONTS = sys.argv[1:4]
SIZES = [(640, 480), (1280, 1024), (1920, 1080), (2560, 1080), (3440, 1440), (3840, 1600), (3840, 1080), (5120, 1440), (7680, 2160), (2560, 720)]
CONFIG, WHITE, VIEW, PS, SNAP = 0x3024B6A0, 0x3024E4B0, 0x30275EB0, 0x3026D9E4, 0x30259548
NAMES = {'fonts/normalFont': 16, 'fonts/smallFont': 12, 'fonts/bigFont': 24, 'fonts/extraBigFont': 32, 'fonts/boldFont': 30, 'fonts/consoleFont': 18}
DATA = {n: open(f'{FONTS}/fontimage_{n}.dat', 'rb').read() for n in NAMES.values()}
total, failed, seen = 0, 0, {}


def check(name, ok, *more):
    global total, failed
    total += 1
    seen.setdefault(name, [0, 0])[not ok] += 1
    if not ok:
        failed += 1
        if seen[name][1] <= 3: print('FAIL', name, *more)


def close(a, b, tol=0.03):
    return len(a) == len(b) and all(abs(x - y) <= tol if isinstance(x, float) and isinstance(y, float) else x == y for x, y in zip(a, b))


def glyph(size, ch):
    return struct.unpack_from('<2i3f2i4fi32s', DATA[size], 80 * ch)


def font_scale(size):
    return struct.unpack_from('<f', DATA[size], 256 * 80)[0]


def pick(font, scale, h):  # the picker of the game's UI DLL, 0x40008080
    s = scale * h / 480
    if font in (2, 3, 5): return {2: 24, 3: 12, 5: 18}[font]
    if s <= .25: return 12
    if font == 4: return 16 if s < .4 else 30
    return 32 if s >= .55 else 24 if s >= .4 else 16


def width(size, text, scale, limit=0):
    w, n, i = 0, 0, 0
    while i < len(text) and (limit <= 0 or n < limit):
        if text[i] == 94 and i + 1 < len(text) and 48 <= text[i + 1] <= 57: i += 2; continue
        w += glyph(size, text[i])[4]; i += 1; n += 1
    return w * scale * font_scale(size)


class Game(DLL):
    """A game DLL with a stand-in engine that writes down every drawing call."""
    def __init__(s, file, w, h, patched, base=None, n=None):
        super().__init__(f'{PATCHED if patched else STOCK}/{file}', f'{PATCHED}/{file[:-4]}.sym' if patched else None, base)
        s.w, s.h, s.patched, s.cg = w, h, patched, 'cgame' in file
        s.n = dict(config=0x50, color=0x4A, pic=0x4B, gradient=0x4C, turned=0x4D, quad=0x4E, text=0x37, cursor=0x38, width=0x35, height=0x36, font=0x34, shader=0x31, scene=0x47) if s.cg else \
              dict(config=0x33, color=0x22, pic=0x23, text=0x39, cursor=0x3A, width=0x37, height=0x38, font=0x36, shader=0x1A)
        s.by = {v: k for k, v in s.n.items()}
        s.events, s.shaders = [], {}
        s.handler = s.engine
        s.sysptr = s.a(0x3006E980 if s.cg else 0x4003AA58)
        # Our menu code asks Windows for functions. The answer here is "not found", so it writes no log.
        if not s.cg: s.w32(s.a(0x4002B054), s.alloc(b'\x31\xC0\xC2\x08\x00'), s.alloc(b'\x31\xC0\xC2\x04\x00'))
        s.call(s.exp['dllEntry'], STUB)
        config = s.a(CONFIG if s.cg else 0x40204FEC)
        s.sys('config', config)
        s.wf(s.a(0x3024B740 if s.cg else 0x401E6D80), w / 640)
        s.wf(s.a(0x3024B744 if s.cg else 0x401E6D7C), h / 480)
        s.w32(s.a(WHITE if s.cg else 0x4020508C), 4242)
        for k, (name, size) in enumerate(NAMES.items()):
            s.sys('font', s.text(name), size, s.fontbuf(k), 0)
        s.events.clear()
        s.mark, s.clean = s.heap, bytes(s.mu.mem_read(s.base, 0x340000 if s.cg else 0x21C000))
        s.own = s.base + (0x355000 if s.cg else 0x220000)
        s.own_clean = bytes(s.mu.mem_read(s.own, 0x2000)) if patched else b''

    def reset(s):
        s.heap = s.mark
        s.mu.mem_write(s.base, s.clean)
        if s.patched: s.mu.mem_write(s.own, s.own_clean)
        s.events.clear()

    def fontbuf(s, k):
        if not hasattr(s, 'fonts'): s.fonts = [s.alloc(bytes(20616)) for _ in range(6)]
        return s.fonts[k]

    def text(s, t): return s.alloc((t if isinstance(t, bytes) else t.encode()) + b'\0')
    def string(s, p):
        b = bytes(s.mu.mem_read(p, 256)); return b[:b.index(0)]
    def sys(s, name, *a): return s.call(s.r32(s.sysptr)[0], s.n[name], *a)

    def engine(s, a):
        k = s.by.get(a[0]); f = [ff(v) for v in a]
        if s.cg and a[0] in (0x39, 0x3A): return a[1]  # translation: the text itself
        if k == 'config': s.w32(a[1] + 0x84, s.w, s.h)
        elif k == 'font': s.mu.mem_write(a[3], DATA[a[2]] + s.string(a[1]).ljust(64, b'\0'))
        elif k == 'shader': return s.shaders.setdefault(s.string(a[1]).lower(), 9000 + len(s.shaders))
        elif k == 'width': return int(width(pick(a[2], f[3], s.h), s.string(a[1]), f[3], struct.unpack('<i', struct.pack('<I', a[4]))[0]))
        elif k == 'height': return int(ff(a[2]) * 48)
        elif k == 'color': s.events.append(('color',) + (s.rf(a[1], 4) if a[1] else ()))
        elif k == 'pic': s.events.append(('pic', *f[1:9], a[9]))
        elif k == 'gradient': s.events.append(('gradient', *f[1:9], *a[9:12]))
        elif k == 'turned': s.events.append(('turned', *f[1:10], a[10]))
        elif k == 'quad': s.events.append(('quad', *s.rf(a[1], 8), a[3]))
        elif k == 'text': s.events.append(('text', f[1], f[2], a[3], f[4], s.rf(a[5], 4), s.string(a[6]), f[7], *a[8:10]))
        elif k == 'cursor': s.events.append(('cursor', f[1], f[2], a[3], f[4], s.rf(a[5], 4), s.string(a[6]), *a[7:11]))
        elif k == 'scene': s.events.append(('scene', *s.r32(a[1], 4), *s.rf(a[1] + 16, 2), s.r32(a[1] + 24, 14)))
        return 0

    def run(s, va, *a, **r):
        s.events.clear()
        s.result = s.call(s.a(va), *a, **r)
        return list(s.events)


def pair(file, w, h, base=None):
    """The patched DLL at w x h, and the stock DLL at 4:3 with the same height."""
    wide = w * 3 > h * 4
    p, o = Game(file, w, h, True, base), Game(file, h * 4 // 3 if wide else w, h, False)
    return p, o, (w - h * 4 / 3) / 2 if wide else 0


def glyphs(o, e, h, shift, shaders):
    """What a stock text call should look like as single pictures: even scale, moved by shift."""
    if e[0] == 'cursor': _, x, y, font, scale, color, s, cursor, ch, limit, style = e; adjust = 0
    else: _, x, y, font, scale, color, s, adjust, limit, style = e
    size, u, out = pick(font, scale, h), h / 480, []
    k = scale * font_scale(size)
    def run(s, x, y, dark):
        out.append(('color', *((0.0, 0.0, 0.0, color[3]) if dark else color))); n = i = 0
        while i < len(s) and (limit <= 0 or n < limit):
            if s[i] == 94 and i + 1 < len(s) and 48 <= s[i + 1] <= 57:
                c = min(s[i + 1] - 48, 7)
                if not dark: out.append(('color', float(c & 1), float(c >> 1 & 1), float(c >> 2 & 1), color[3]))
                i += 2; continue
            g = glyph(size, s[i])
            if g[5] > 0 and g[6] > 0 and s[i] != 32:
                out.append(('pic', shift + (x + g[3] * k) * u, (y - g[2] * k) * u, g[5] * k * u, g[6] * k * u, *g[7:11], shaders[g[12].split(b'\0')[0].lower()]))
            x += adjust if font == 5 and adjust > 0 else g[4] * k + adjust; i += 1; n += 1
        out.append(('color',))
        return x
    if s and style in (3, 6): run(s, x + style / 3, y + style / 3, True)
    if s: run(s, x, y, False)
    if e[0] == 'cursor':
        run(bytes([ch]), x + (width(size, s, scale, cursor) if cursor else 0), y, False)
    return out


def expected(p, o, events, side, shift=0, raw=False):
    """Stock 4:3 calls, moved. raw: the scope, whose black sides must reach the edges of the wide screen."""
    out = []
    for e in events:
        k = e[0]
        if side and k in ('text', 'cursor') and e[6 if k == 'text' else 6]: out += glyphs(o, e, p.h, side + shift, p.shaders)
        elif not side or k in ('color', 'text', 'cursor', 'scene'): out.append(e)
        elif k == 'quad': out.append((k, *(v + (0 if i & 1 else side + shift) for i, v in enumerate(e[1:9])), e[9]))
        else:
            x, w = e[1], e[3]
            left, right = x <= .5, x + w >= o.w - .5
            if raw and k == 'pic' and left != right and e[5] == e[7]:  # one column of the scope picture, stretched to the edge
                e = (k, x if left else x + side, e[2], w + side, *e[4:])
            elif left and right and not raw: e = (k, x * p.w / o.w, e[2], w * p.w / o.w, *e[4:])
            else: e = (k, x + side + shift, e[2], w, *e[4:])
            out.append(e)
    return out


def flat(e): return [v for x in e for v in (x if isinstance(x, tuple) else (x,))]
def same(a, b, tol): return len(a) == len(b) and all(close(flat(x), flat(y), tol) for x, y in zip(a, b))
def first(a, b, tol=.06):
    for x, y in zip(a, b):
        if not close(flat(x), flat(y), tol): return x, y
    return len(a), len(b)


# ---- uo_cgamex86.dll ----

HUD = [  # item number, x, y, width, height from ui/hud.menu; the side it should keep to, judged by where it sits in 4:3
    (20, 100, 434.375, 40, 40), (90, 100, 434.375, 40, 40), (91, 120, 454.375, 40, 40), (84, -25, 345, 160, 160), (85, -25, 345, 160, 160),
    (86, -25, 345, 160, 160), (88, -25, 345, 160, 160), (89, -25, 345, 160, 160), (82, 242.5, 431, 320, 20), (6, 557.5, 421.625, 80, 40),
    (83, 537.5, 430.375, 20, 20), (81, 242.5, 446, 320, 30), (5, 570, 444.625, 55, 40), (93, 501, 460, 130, 12), (79, 502, 461, 128, 10), (72, 300, 325, 40, 40)]


def world(g, fov=80.0):
    """Enough of a running mission for the HUD functions: a weapon, a snapshot, a view."""
    a = g.a
    g.reset()
    names = [g.text('gfx/reticle/x'), g.text('')]
    weapon = bytearray(0x800)
    put = lambda o, f, *v: struct.pack_into('<' + f, weapon, o, *v)
    for o in range(0, 0x100, 4): put(o, 'I', names[1])
    put(0, 'I', 1); put(0x7C, 'I', 0)
    put(0x108, '2I', names[0], names[0]); put(0x110, '4i', 24, 16, 6, 0)
    put(0x280, '2I', names[1], 0); put(0x288, '2f', 480, 480)
    put(0x278, '2f', .4, .4); put(0x298, '4f', 4, 3, 5, 6); put(0x2A4, 'f', 7); put(0x2C0, 'f', .2); put(0x3C0, '3f', 1, .5, .5)
    g.weapon = g.alloc(bytes(weapon))
    g.w32(a(0x3013D478), g.alloc(struct.pack('<64I', *[g.weapon] * 64)))
    g.w32(a(0x30275DF0), g.weapon)
    for i in range(64):
        for k in range(0, 0x1BC, 4): g.w32(a(0x3021E840) + i * 0x1BC + k, 100 + k // 4)
    label = g.text('M1A1 Thompson')
    for i in range(64): g.w32(a(0x3021E840) + i * 0x1BC + 0xB4, label, label)
    snap = bytearray(0x9000)
    struct.pack_into('<3I', snap, 0x114, 60, 100, 100)
    g.w32(a(SNAP), *[g.alloc(bytes(snap))] * 2)
    now = 1000
    g.w32(a(0x3026D9D4), now); g.w32(a(0x3034004C), now - 100); g.w32(a(0x3013D474), 64); g.w32(a(0x3024AECC), 1)
    g.w32(a(0x3026DF00), 0xFFFFFFFF); g.w32(a(0x3026DD00), 90); g.w32(a(0x3027B740), 0x0100000E)
    g.w32(a(0x3025868C), 1); g.wf(a(0x3027B2C8), 1.0); g.wf(a(0x30251848), 1024.0); g.wf(a(0x3022C768), 500.0)
    for i in range(4):  # objectives, 500 units north, and friends
        g.w32(a(0x30276DB0) + 0x418 * i, 4); g.wf(a(0x30276DB4) + 0x418 * i, 500.0, 200.0 * i, 0.0)
        g.w32(a(0x302767B0) + 16 * i, now); g.wf(a(0x302767B4) + 16 * i, 300.0, 90.0 * i, 45.0)
    g.wf(a(0x302524A8), 1.0); g.wf(a(0x30256288), 1.0); g.wf(a(0x302587A8), 1.0); g.w32(a(0x302500AC), 1); g.w32(a(0x30250F4C), 1)
    # The table of menu services: key names are empty, translations are the text itself, everything else does nothing.
    g.mu.mem_write(STUB + 0x200, bytes.fromhex('8B442408C60000C3'))
    g.mu.mem_write(STUB + 0x240, bytes.fromhex('8B442404C3'))
    g.w32(a(0x3013D4E4), g.alloc(struct.pack('<128I', *[STUB + 0x200 if i == 0xA8 // 4 else STUB + 0x240 if i == 0x20 // 4 else STUB + 0x300 for i in range(128)])))
    tall = math.degrees(2 * math.atan(math.tan(math.radians(fov / 2)) * g.h / g.w))
    g.w32(a(VIEW), 0, 0, g.w, g.h); g.wf(a(VIEW) + 16, fov, tall)
    g.wf(a(VIEW) + 0x24, 1, 0, 0, 0, 1, 0, 0, 0, 1)
    return g


def cgame(w, h, base):
    p, o, side = pair('uo_cgamex86.dll', w, h, base)
    tag = f'{w}x{h}' + (' moved' if base else '')
    wide = w * 3 > h * 4
    tol = .5 if h * 4 % 3 else .06  # a 4:3 screen of height 1600 has no whole width, so its reference is up to half a pixel off
    def compare(name, va, *args, shift=0, raw=False, need=1, setup=None, wrapper=None, **regs):
        for g in (o, p):
            world(g)
            if setup: setup(g)
        conv = lambda g: [x(g) if callable(x) else x for x in args]
        rr = lambda g: {k: x(g) if callable(x) else x for k, x in regs.items()}
        want = expected(p, o, o.run(va, *conv(o), **rr(o)), side, shift, raw)
        if wrapper: p.events.clear(); p.call(p.sym[wrapper], *conv(p), **rr(p)); got = list(p.events)
        else: got = p.run(va, *conv(p), **rr(p))
        check(name, len([e for e in got if e[0] != 'color']) >= need and same(got, want, tol), tag, first(got, want, tol) if got or want else 'nothing drawn')
        return got

    check('widescreen factor', close(p.rf(p.sym['g_k']), [max(1.0, w * 3 / (h * 4))], 1e-5), tag)
    # The view, through the game's own scene call.
    for fov in (80.0, 65.0, 40.0, 10.0):
        world(p, fov); p.events.clear(); p.sys('scene', p.a(VIEW))
        t = math.tan(math.radians(fov / 2))
        fx, fy = (math.degrees(2 * math.atan(t * (.75 * w / h))), math.degrees(2 * math.atan(t * .75))) if wide else (fov, math.degrees(2 * math.atan(t * h / w)))
        e = p.events[0]
        check('field of view', close(e[1:7], (0, 0, w, h, fx, fy), .003), tag, fov, e[:7], fx, fy)
        check('field of view kept by the game', close(p.rf(p.a(VIEW) + 16, 2), (fov, fy), .003), tag)
        p.events.clear(); p.sys('scene', p.a(VIEW)); check('same view drawn twice', close(p.events[0][5:7], (fx, fy), .003), tag, p.events[0][5:7])
        other = p.alloc(struct.pack('<4i2f14i', 0, 0, 300, 100, 50, 20, *[0] * 14)); p.events.clear(); p.sys('scene', other)
        check('other scenes untouched', close(p.events[0][5:7], (50.0, 20.0), 1e-4), tag)
    # Pictures and fills through the game's own helpers.
    col = lambda g: g.alloc(struct.pack('<4f', 1, .5, .25, 1))
    for r in ((300, 325, 40, 40), (100, 434.375, 40, 40), (557.5, 421, 80, 40), (-25, 345, 160, 160), (0, 0, 640, 480), (0, 0, 640, 60), (-10, -10, 650, 490), (0, 0, 320, 480)):
        compare('picture', 0x30013B70, *map(float, r), 7)
        compare('fill', 0x300135B0, *map(float, r), col)
    for angle in (0.0, 30.0, 90.0, 217.0):
        compare('turned picture', 0x30013C30, 60.0, 395.0, 40.0, 40.0, angle, 9)
        compare('turned about a point', 0x30013DC0, 320.0, 240.0, 0x3005C864, angle, 9, edx=lambda g: g.alloc(struct.pack('<8f', -20, -50, 20, -50, 20, -20, -20, -20)))
    # Whole HUD functions, with the state of a running mission.
    # Crosshair pictures look as they did at 1024x768; near a whole number, exactly that. Scopes keep their sizes.
    factor = h / 768
    if abs(factor - round(factor)) < .2: factor = round(factor)
    def larger(g, weapon, *sizes): g.w32(weapon + 0x110, *(sizes if g.patched or not wide else [int(v * max(factor, 1) + .5) for v in sizes]))
    for spread in (0.0, 120.0, 255.0):
        compare('crosshair', 0x300117D0, wrapper='w_crosshair', need=5, setup=lambda g: (larger(g, g.weapon, 24, 16), g.sys('scene', g.a(VIEW)), g.wf(g.a(0x3026DFFC), spread)))
        check('weapon data put back', p.r32(p.weapon + 0x110, 3) == (24, 16, 6), tag)
    def mounted(own):
        def f(g):
            g.gun = g.alloc(bytes(g.mu.mem_read(g.weapon, 0x800))) if own else g.weapon
            larger(g, g.gun, *((20, 10) if own else (24, 16)))
            g.w32(g.a(0x3013D478), g.alloc(struct.pack('<3I', 0, g.weapon, g.gun))); g.w32(g.a(0x3026DA58), 0x2000); g.w32(g.a(0x3026DF88), 70); g.w32(g.a(0x3027B740) + 70 * 0x188, 0x02000000)
        return f
    for own in (True, False):
        compare('mounted gun', 0x300117D0, wrapper='w_crosshair', setup=mounted(own))
        check('mounted gun data put back', p.r32(p.gun + 0x110, 2) == ((20, 10) if own else (24, 16)), tag)
    def scope(kind):
        def f(g):
            g.wf(g.a(0x3026DAB4), 1.0); g.sys('scene', g.a(VIEW))
            g.w32(g.weapon + 0x280, g.text('gfx/reticle/scope')); g.w32(g.weapon + 0x284, kind)
        return f
    for kind in range(5):
        compare(f'scope type {kind}', 0x300117D0, wrapper='w_crosshair', raw=True, setup=scope(kind))
    def flag(*bits):
        def f(g):
            for at, v in bits: g.w32(g.a(at), v)
        return f
    compare('prone icon', 0x300117D0, wrapper='w_crosshair', need=2, setup=flag((0x3026DA58, 0x100000)))
    compare('stand icon', 0x300117D0, wrapper='w_crosshair', need=2, setup=flag((0x3026DA58, 0x100000), (0x3026DFF0, 1)))
    compare('friendly fire icon', 0x30011FA0, setup=flag((0x3026D9F0, 0x1000000)))
    compare('weapon list', 0x300339A0, wrapper='w_weapon_select', shift=side,
            setup=lambda g: (g.w32(g.a(0x3026D9D4), 1000), g.w32(g.a(0x3034004C), 900), g.w32(g.a(0x3026DF00), 0xFFFFFFFF), g.mu.mem_write(g.a(0x3026DF10), bytes(range(8)))))
    compare('objectives', 0x30026FF0, wrapper='w_objectives', shift=-side, need=3,
            setup=lambda g: (g.w32(g.a(0x30275F6C), 1), g.w32(g.a(0x3026D9D4), 1000), g.w32(g.a(0x30275F74), 990), g.w32(g.a(0x3024EF90), 55), g.w32(g.a(0x3024EF94), 56), g.w32(g.a(0x3024EF98), 57),
                             [(g.w32(g.a(0x30276DB0) + 0x418 * i, 1 + i), g.mu.mem_write(g.a(0x30276DC0) + 0x418 * i, b'Take the bridge\0')) for i in range(4)]))
    for item, *r in HUD:
        middle = r[0] + r[2] / 2
        s = 0 if item == 72 else -side if middle < 213 else side
        args = [*map(float, r), 0.0, 0.0, item, 0, 0, 0.0, 0, .3, col, 88, 3]
        world(o); world(p)
        for g in (o, p):
            if item in (90, 91): g.w32(g.a(0x3026DA58), 0x100000); g.w32(g.a(0x3026DFEC), 1)
            if item == 72: g.w32(g.a(0x30340DCC), 1); g.w32(g.a(0x302763F4), 5); g.w32(g.a(0x3024E4D0) + 20, 77); g.w32(g.a(0x302763FC), 0x2000); g.w32(g.a(0x302763F8), 990)
        o.events.clear(); p.events.clear()
        try:
            o.call(0x30025690, *[x(o) if callable(x) else x for x in args]); p.call(p.sym['w_owner_draw'], *[x(p) if callable(x) else x for x in args])
        except Exception as e: check(f'HUD item {item}', False, tag, repr(e)); continue
        want = expected(p, o, o.events, side, s)
        drawn[item] = max(drawn.get(item, 0), len([e for e in want if e[0] != 'color']))
        check(f'HUD item {item}', same(p.events, want, tol), tag, first(p.events, want, tol))
    texts(p, o, side, tag)


# ---- Text, in both files ----

LINES = [b'Hello World', b'5', b'^1Red^7 and ^2green', b'The quick brown fox jumps over the lazy dog 0123456789.,:;!?', 'Stra\u00dfe \u00e9t\u00e9'.encode('cp1252'), b'a  b', b'^', b'100^']


def texts(p, o, side, tag):
    for font, scale in ((0, .2), (0, .3), (0, .45), (0, .6), (1, .3), (2, .4), (3, .22), (4, .25), (4, .5), (5, .25)):
        for line in LINES:
            for style, limit, adjust in ((0, 0, 0.0), (3, 0, 0.0), (6, 5, 0.0), (0, 0, 6.0 if font == 5 else 1.5)):
                ev = []
                for g in (o, p):
                    g.reset()
                    g.sys('text', 100.0, 200.0, font, scale, g.alloc(struct.pack('<4f', 1, .5, .25, .75)), g.text(line), adjust, limit, style)
                    ev.append(list(g.events))
                want = expected(p, o, ev[0], side)
                check('text', same(ev[1], want, .1), tag, font, scale, line, style, first(ev[1], want, .1))
        ev = []
        for g in (o, p):
            g.reset()
            g.sys('cursor', 100.0, 200.0, font, scale, g.alloc(struct.pack('<4f', 1, .5, .25, .75)), g.text('savegame'), 4, 124, 0, 0)
            ev.append(list(g.events))
        want = expected(p, o, ev[0], side)
        check('text with cursor', same(ev[1], want, .1), tag, first(ev[1], want, .1))
    # Anything unusual stays with the engine: unknown width, line breaks.
    for line, factor in ((b'Hello World', 3.0), (b'two\nlines', 1.0)):
        p.reset(); old = p.handler
        p.handler = lambda a: int(old(a) * factor) if p.by.get(a[0]) == 'width' else old(a)
        p.sys('text', 100.0, 200.0, 0, .3, p.alloc(struct.pack('<4f', 1, 1, 1, 1)), p.text(line), 0.0, 0, 0); p.handler = old
        check('unusual text left to the engine', [e[0] for e in p.events] == ['text'], tag, p.events[:2])


# ---- uo_uix86.dll ----

def menus(w, h, base):
    p, o, side = pair('uo_uix86.dll', w, h, base)
    tag = f'ui {w}x{h}' + (' moved' if base else '')
    tol = .5 if h * 4 % 3 else .06
    check('widescreen factor', close(p.rf(p.sym['g_k']), [max(1.0, w * 3 / (h * 4))], 1e-5), tag)
    for x, y, ww, hh in ((0, 0, 640, 480), (0, 0, 640, 320), (0, 320, 640, 160), (385, 145, 140, 15), (-206 + 204, -2, 642, 482), (204, 160, 235, 120), (0, 0, 320, 480)):
        got = []
        for g in (o, p):
            g.reset(); sx, sy = g.w / 640, h / 480
            g.call(g.a(0x40018A50), x * sx, y * sy, ww * sx, hh * sy, 0.0, 0.0, 1.0, 1.0, 33); got.append(list(g.events))
        want = expected(p, o, got[0], side)
        if side and x <= 0 and x + ww >= 640:  # a background: 4:3 in the middle, black at the sides
            bar = lambda left: ('pic', left, y * sy, side, hh * sy, 0.0, 0.0, 1.0, 1.0, 4242)
            want = [('color', 0.0, 0.0, 0.0, 1.0), bar(0.0), bar(w - side), ('color',), ('pic', side, y * sy, w - 2 * side, hh * sy, 0.0, 0.0, 1.0, 1.0, 33)]
        check('menu picture', same(got[1], want, tol), tag, first(got[1], want, tol))
    for sx in (1.0, 2.0):  # thin frame lines, a width given in real pixels
        p.reset(); p.call(p.a(0x40018A50), 100.0, 10.0, sx, 50.0, 0.0, 0.0, 1.0, 1.0, 33)
        check('thin frame line', p.events[0][3] >= min(1.0, sx) and p.events[0][3] <= sx, tag, p.events)
    texts(p, o, side, tag)


drawn = {}
if __name__ == '__main__':
    for w, h in SIZES: cgame(w, h, None)
    for w, h in SIZES: menus(w, h, None)
    cgame(5120, 1440, 0x20000000)
    menus(5120, 1440, 0x20000000)
    for k, (ok, bad) in seen.items(): print(f'{k}: {ok} ok, {bad} failed')
    print('HUD items that drew nothing in this set-up:', [k for k, n in drawn.items() if not n])
    print(total, 'checks,', failed, 'failed')
    sys.exit(failed > 0)
