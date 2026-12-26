# Full width pictures in the patched DLLs: menu backgrounds, loading screens and briefings keep 4:3, fills do not.
#   python test_image.py <build folder> <stock folder>
import os, sys
from emu import *
B, O = sys.argv[1:3]; UO = os.path.exists(os.path.join(B, 'uo_uix86.dll'))
SIZES = [(5120, 1440), (3840, 1080), (7680, 2160), (3440, 1440), (2560, 1080), (3840, 1600), (1920, 1080), (1366, 768), (1600, 1200), (1280, 1024), (640, 480)]
n = bad = 0
def check(what, ok, extra=''):
    global n, bad; n += 1
    if not ok: bad += 1; print('FAIL', what, str(extra)[:500])
FILES = {  # patched, symbols, stock, engine pointer, solid image, requests: config, name, color, picture, text
 'menu': (('uo_uix86.dll', 'uo_uix86.sym', 'uo_uix86.dll', 0x4003aa58, 0x4020508c) if UO else ('uix86.patched.dll', 'uix86.sym', 'uix86.dll', 0x40034030, 0x401de76c)) + ((0x33, 0x1a, 0x22, 0x23, 0x39),),
 'cgame': (('uo_cgamex86.dll', 'uo_cgamex86.sym', 'uo_cgamex86.dll', 0x3006e980, 0x3024e4b0) if UO else ('cgamex86.patched.dll', 'cgamex86.sym', 'cgamex86.dll', 0x300657e8, 0x301016d0)) + ((0x50, 0x31, 0x4a, 0x4b, 0x37),)}
class Game:
    def __init__(s, which, w, h, base=None, stock=False):
        p, sy, o, ptr, white, s.req = FILES[which]; s.w, s.h = w, h
        s.d = d = DLL(os.path.join(O, o) if stock else os.path.join(B, p), None if stock else os.path.join(B, sy), base)
        s.names = {}; s.pics = []; s.color = (1, 1, 1, 1); s.flags = []
        def engine(a):
            if a[0] == s.req[0]: d.w32(a[1] + 0x84, w, h)
            elif a[0] == s.req[1]:
                t = bytes(d.mu.mem_read(a[1], 200)).split(b'\0')[0].decode().lower(); s.flags.append(a[2]); return s.names.setdefault(t, 100 + len(s.names))
            elif a[0] == s.req[2]: s.color = d.rf(a[1], 4) if a[1] else (1, 1, 1, 1)
            elif a[0] == s.req[3]: s.pics.append((a[9], tuple(round(ff(x), 3) for x in a[1:5]), s.color, tuple(ff(x) for x in a[5:9])))
            return 0
        d.handler = engine; d.windows(*((0x4002b058, 0x4002b054) if UO else (0x4002a040, 0x4002a03c)), {}) if which == 'menu' else None
        d.call(d.exp['dllEntry'], STUB); s.sys = d.r32(d.a(ptr))[0]; s.call(s.req[0], d.alloc(bytes(0x4000)))
        s.white = s.name('white'); d.w32(d.a(white), s.white); s.pics = []
    def call(s, *a): return s.d.call(s.sys, *a)
    def name(s, t, flags=5): return s.call(s.req[1], s.d.alloc(t.encode() + b'\0'), flags)
    def paint(s, h): s.call(s.req[2], s.d.alloc(struct.pack('<4f', *h)) if h else 0)
    def pic(s, h, y=0, hh=480, x=0, ww=640):
        s.pics = []; s.call(s.req[3], x * s.w / 640, y * s.h / 480, ww * s.w / 640, hh * s.h / 480, 0.0, 0.0, 1.0, 1.0, h); return s.pics
def near(a, b, t=.02): return len(a) == len(b) and all(abs(x - y) <= t for x, y in zip(a, b))
def fitted(g, q, h, y, hh, alpha, after):
    w, u = g.w, g.h / 480; m = 640 * u; e = (w - m) / 2
    return (len(q) == 3 and near(q[2][1], (e, y * u, m, hh * u)) and q[2][0] == h and near(q[2][2], after) and q[2][3] == (0, 0, 1, 1)
        and near(q[0][1], (0, y * u, e, hh * u)) and near(q[1][1], (w - e, y * u, e, hh * u)) and all(k[0] == g.white and near(k[2], (0, 0, 0, alpha), 1e-6) for k in q[:2]))
def whole(g, q, h, y, hh): return len(q) == 1 and q[0][0] == h and near(q[0][1], (0, y * g.h / 480, g.w, hh * g.h / 480))
ART = {'menu': ['main_back_top', 'main_back_bottom', 'main_back_top_british', 'main_back_bottom_soviet', 'ui/assets/backscreen', 'levelshots/dawnville.tga', 'levelshots/loadscreen/loading_american.tga',
                'levelshots/victoryscreen/victory_american', 'levelshots/deadscreen/defeat_russian', 'ui/assets/eoc/us/aar_us_backdrop_upper.dds', 'ui/assets/menu@bloodfade.tga', 'levelshots/unknownsave'],
       'cgame': ['levelshots/campaign_briefings/US_intro/Foley.dds', 'levelshots\\campaign_briefings\\uk_mid\\uk_mid_1.dds', 'levelshots/brecourt.tga']}
FILL = {'menu': ['ui/assets/fadebox.tga', 'black', 'ui/assets/BLACKGRAD.tga', 'white'], 'cgame': ['black', 'white', 'ui/assets/fadebox.tga', 'gfx/hud/scope.tga', 'binocular_overlay', 'levelshot']}
for which in FILES:
  for base in (None, 0x20000000):
    for w, h in SIZES:
        at = '%s %dx%d %s ' % (which, w, h, base); g = Game(which, w, h, base); wide = w * 3 > h * 4
        for t in ART[which]:
            k = g.name(t); check(at + 'number kept ' + t, k == g.names[t.lower()], k)
            for y, hh in ((0, 480), (0, 320), (320, 160), (120, 240), (0, 80)):
                for c in (None, (1, 1, 1, .25), (.5, .4, .3, 1)):
                    g.paint(c); q = g.pic(k, y, hh); c = c or (1, 1, 1, 1)
                    check(at + '%s %d %d %s' % (t, y, hh, c), fitted(g, q, k, y, hh, 1 if which == 'menu' else c[3], c) if wide else whole(g, q, k, y, hh) and near(q[0][2], c), q)
                    check(at + 'color afterwards', near(g.color, c), g.color)
            q = g.pic(k, 100, 90, 200, 120); u = h / 480; check(at + 'small picture ' + t, len(q) == 1 and (not wide or near(q[0][1], (w / 2 - 120 * u, 100 * u, 120 * u, 90 * u))), q)
        for t in FILL[which]:
            k = g.name(t); g.paint((0, 0, 0, .7)); q = g.pic(k); check(at + 'fill ' + t, whole(g, q, k, 0, 480) and near(q[0][2], (0, 0, 0, .7)), q); q = g.pic(k, 445, 35); check(at + 'bar ' + t, whole(g, q, k, 445, 35), q)
        g.paint(None)
        if wide:   # numbers handed out anew: the old meaning is gone
            a, b = g.name(ART[which][0]), g.name(FILL[which][0]); g.names[ART[which][0].lower()], g.names[FILL[which][0].lower()] = b, a; g.name(ART[which][0]); g.name(FILL[which][0])
            check(at + 'numbers swapped: picture', len(g.pic(b)) == 3); check(at + 'numbers swapped: fill', len(g.pic(a)) == 1)
            if which == 'cgame':
                for j in range(70): k = g.name('levelshots/x%d.tga' % j); check(at + 'many pictures', len(g.pic(k)) == 3)
            check(at + 'missing picture', len(g.pic(0)) == 1)
            lay = g.d.alloc(b'levelshots/zz.tga\0'); check(at + 'flags are passed on', (g.call(g.req[1], lay, 9), g.flags[-1])[1] == 9)
# the menu DLL's own way to the picture of the mission that is loading: name from the setting "mapname", then the picture
show, shared, xs, ys = (0x40009410, 0x401be428, 0x401e6d80, 0x401e6d7c) if UO else (0x40009190, 0x401bd354, 0x401c0460, 0x401c045c)
for base in (None, 0x20000000):
    for w, h in SIZES:
        got = []
        for stock in (True, False):
            g = Game('menu', w, h, base, stock); d = g.d; d.wf(d.a(xs), w / 640); d.wf(d.a(ys), h / 480)
            table = d.alloc(bytes(0x100)); d.w32(d.a(shared), table); d.w32(table + 0x60, d.alloc(bytes.fromhex('8b442408c70064616d00c3')))   # answers "dam"
            g.pics = []; d.call(d.a(show), esi=d.alloc(struct.pack('<4f', 0, 0, 640, 480))); got.append((g, g.pics))
        at = 'loading picture %dx%d %s' % (w, h, base); check(at + ' name', all('levelshots/dam.tga' in g.names for g, q in got), got[0][0].names)
        k = got[0][0].names.get('levelshots/dam.tga'); check(at + ' original: whole width', whole(got[0][0], got[0][1], k, 0, 480), got[0][1])
        k = got[1][0].names.get('levelshots/dam.tga'); check(at, (fitted(got[1][0], got[1][1], k, 0, 480, 1, (1, 1, 1, 1)) if w * 3 > h * 4 else whole(got[1][0], got[1][1], k, 0, 480)), got[1][1])
print(n, 'checks,', bad, 'failed'); sys.exit(bad > 0)
