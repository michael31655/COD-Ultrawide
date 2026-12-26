# Movies in the patched menu DLL, with a model of the engine: pictures wait and are drawn together, a movie is drawn at once.
#   python test_movie.py <build folder>
import os, sys
from emu import *
UO = os.path.exists(os.path.join(sys.argv[1], 'uo_uix86.dll'))
P = os.path.join(sys.argv[1], 'uo_uix86.dll' if UO else 'uix86.patched.dll'); SYM = P[:-4] + '.sym' if UO else P[:-12] + '.sym'
STOCK = sys.argv[2] if len(sys.argv) > 2 else None
SLOT, SYS, MODS = (0x877558, 0x4003aa58, (0x4002b058, 0x4002b054)) if UO else (0x86a4a8, 0x40034030, (0x4002a040, 0x4002a03c))
WHITE_AT, OTHER_AT, COUNT = (0x4020508c, 0x40204fcc, 0x401be43c) if UO else (0x401de76c, 0x401de6ac, 0x401bd368)
WHITE, OTHER = 11, 12
n = bad = 0
def check(what, ok, extra=''):
    global n, bad; n += 1
    if not ok: bad += 1; print('FAIL', what, str(extra)[:400])
class Game:
    def __init__(s, w, h, base=None, slot=True, start=True):
        s.d = d = DLL(P, SYM, base); s.w, s.h = w, h; s.clock = 1000; s.log = b''; s.keys = bytearray(256); s.front = {}; s.reads = 0
        d.mu.mem_map(SLOT & ~0xfff, 0x2000)
        s.queue, s.screen, s.color, s.extents, s.calls = [], [], None, {}, []
        text = lambda p: bytes(d.mu.mem_read(p, 400)).split(b'\0')[0].decode()
        def engine(a):
            s.calls.append(a[0])
            if a[0] == 0x33: d.w32(a[1] + 0x84, w, h)
            elif a[0] == 0x22: s.color = d.rf(a[1], 4) if a[1] else (1, 1, 1, 1)
            elif a[0] == 0x23: s.queue.append((a[9], s.color, tuple(ff(x) for x in a[1:5])))
            elif a[0] == 0x50: s.extents[a[1]] = tuple(x - (x >> 31 << 32) for x in a[2:6]); return 77
            elif a[0] == 0x4f: s.draw(a[1]); return 78
        def write(f, p, c, done, o): s.log += bytes(d.mu.mem_read(p, c)); return 1
        def name(m, p, c): d.mu.mem_write(p, b'C:\\Game\\x.exe\0'); return 13
        def pixels(x, y, a, b, f, t, p): s.reads += 1; assert 0 <= x < w and 0 <= y < h, (x, y); d.mu.mem_write(p, bytes([s.light(x)] * 4))
        def keyb(p): d.mu.mem_write(p, bytes(s.keys)); return 1
        d.windows(*MODS, dict(IsBadWritePtr=(2, lambda p, l: not slot), GetTickCount=(0, lambda: s.clock), GetKeyboardState=(1, keyb),
            CreateFileA=(7, lambda *a: 9), WriteFile=(5, write), CloseHandle=(1, lambda h: 1), GetModuleFileNameA=(3, name), GetEnvironmentVariableA=(3, lambda *a: 0), SetEnvironmentVariableA=(2, lambda *a: 1),
            GetLocalTime=(1, lambda p: 0), glGetIntegerv=(2, lambda a, p: d.w32(p, 0x405)), glReadBuffer=(1, lambda b: 0), glReadPixels=(7, pixels)))
        d.handler = engine; d.call(d.exp['dllEntry'], STUB); s.sys = d.r32(d.a(SYS))[0]
        if start: s.call(0x33, d.alloc(bytes(0x4000)))
        d.w32(d.a(WHITE_AT), WHITE); d.w32(d.a(OTHER_AT), OTHER); s.log = b''; s.queue = []
        s.now = [True]
    def call(s, *a): return s.d.call(s.sys, *a)
    def light(s, x):
        v = 0
        for what in s.front.get('p', []):
            if what[0] == 'movie' and what[1] <= x < what[1] + what[3]: v = 200
            if what[0] == 'black' and what[1] <= x < what[1] + what[3]: v = 0
        return v
    def flushq(s, last=False):
        # what the source shows: collected while the image stays the same, drawn when it changes or at the end of the picture
        k = len(s.queue)
        if not last:
            while k and s.queue[k - 1][0] == s.queue[-1][0]: k -= 1
        for sh, c, r in s.queue[:k]:
            if r[2] > 0 and r[3] > 0 and sh == WHITE and c and c[:3] == (0, 0, 0): s.screen.append(('black',) + r)
        s.queue = s.queue[k:]
    def draw(s, handle):
        s.flushq(); x, y, w, h = s.extents[handle]; s.screen.append(('movie', x * s.w / 640, y * s.h / 480, w * s.w / 640, h * s.h / 480))
    def slot(s, name, by=1, target=None):
        d = s.d
        if name is not None: d.mu.mem_write(SLOT, name.encode() + b'\0')
        d.w32(SLOT + 0x124, by)
        if target is not None: d.w32(SLOT + 0x14c, target)
    def end(s): s.d.mu.mem_write(SLOT, b'\0')
    def vm(s, *a): return s.d.call(s.d.exp['vmMain'], *a)
    def frame(s, playing=True, ingame=False):
        s.screen = []; s.queue = []
        if not ingame and s.w * 480 > s.h * 640: s.queue.append((WHITE, (0, 0, 0, 0), (0, 0, s.w, s.h)))
        s.color = (1, 1, 1, 1); s.calls = []; r = s.vm(6)
        if playing: s.draw(0)
        s.flushq(True); s.front['p'] = s.screen; return r
    def seen(s): return s.light(s.w // 2) == 200
sizes = [(5120, 1440), (3840, 1080), (7680, 2160), (5120, 2160), (3440, 1440), (2560, 1080), (3840, 1600), (5120, 1600), (1920, 1080), (1920, 1200)]
for base in (None, 0x42000000):
    for w, h in sizes:
        at = '%dx%d %s ' % (w, h, base); g = Game(w, h, base)
        # the fault: without our part the black lands on the movie
        g.screen = []; g.queue = [(WHITE, (0, 0, 0, 0), (0, 0, w, h))]; g.extents[0] = (0, 0, 640, 480); g.draw(0); g.flushq(True); g.front['p'] = g.screen
        check(at + 'model shows the fault', not g.seen())
        g.extents[0] = (0, 0, 640, 480); g.slot('video/atvi.roq', 1, 500)
        g.vm(7, 0); check(at + 'the old position is cleared', g.d.r32(SLOT + 0x14c)[0] == 0)
        r = g.frame(); check(at + 'answer: no menu', r == 0, r); check(at + 'movie on top', g.seen(), g.screen)
        m = [q for q in g.screen if q[0] == 'movie'][0]; check(at + '4:3', abs(m[3] / m[4] - 4 / 3) < .012, m); check(at + 'centred', abs(m[1] * 2 + m[3] - w) < .01 and m[2] == 0 and m[4] == h, m)
        check(at + 'sides black', g.light(2) == 0 and g.light(w - 3) == 0); check(at + 'black covers the screen', ('black', 0, 0, w, h) in g.screen, g.screen)
        check(at + 'color is left alone', 0x22 not in g.calls, g.calls)
        for k in range(8): g.clock += 100; g.frame()
        log = g.log.decode(); check(at + 'log: name and seen', 'video/atvi.roq\r\n' in log and 'Movie seen after milliseconds = 300' in log and 'left side = 0' in log and 'right side = 0' in log, log)
        reads = g.reads; g.clock += 5000; g.frame(); check(at + 'screen no longer read once seen', g.reads == reads)
        # the next one follows at once: name replaced before anything is asked
        g.keys[27] ^= 1; g.slot('video/IW_logo.roq', 1, 313); g.vm(7, 0); log = g.log.decode()
        check(at + 'second: cleared', g.d.r32(SLOT + 0x14c)[0] == 0); check(at + 'first noted as over, with a key', 'over after milliseconds = 5800' in log and 'pressed meanwhile = 1' in log and 'video/IW_logo.roq' in log, log)
        g.frame(); g.d.w32(SLOT + 0x14c, 40); g.frame(); check(at + 'a running movie keeps its position', g.d.r32(SLOT + 0x14c)[0] == 40)
        g.clock += 700; g.end(); g.d.w32(SLOT + 0x14c, 175); g.frame(False); check(at + 'finished: cleared too', g.d.r32(SLOT + 0x14c)[0] == 0)
        check(at + 'over without a key', g.log.decode().endswith('over after milliseconds = 700\r\nA key or button was pressed meanwhile = 0\r\n'), g.log.decode()[-200:])
        # nothing of this in a mission or in the menus
        g.extents = {}; g.frame(False, True); check(at + 'mission: no movie placed', not g.extents and g.queue == [] and not g.screen, g.extents)
        g.slot('video/duo.bik', 0, 9); g.frame(False, True); check(at + 'menu movie is not moved by the engine part', not g.extents); check(at + 'newer format untouched', g.d.r32(SLOT + 0x14c)[0] == 9)
        # a movie shown by a menu
        g.front = {}; g.screen = []; g.queue = [(WHITE, (0, 0, 0, 0), (0, 0, w, h))]; r = g.call(0x50, 3, 0, 0, 640, 480); check(at + 'result of place kept', r == 77, r); check(at + 'result of draw kept', g.call(0x4f, 3) == 78)
        check(at + 'color set back', g.color == (1, 1, 1, 1), g.color); g.flushq(True); g.front['p'] = g.screen
        m = [q for q in g.screen if q[0] == 'movie'][0]; check(at + 'menu movie 4:3 and seen', g.seen() and abs(m[3] / m[4] - 4 / 3) < .012 and abs(m[1] * 2 + m[3] - w) < .01, g.screen)
        check(at + 'menu movie sides', any(q[:3] == ('black', 0, 0) and abs(q[3] - m[1]) < .01 for q in g.screen) and g.light(2) == 0 and g.light(w - 3) == 0, g.screen)
        g.call(0x50, 3, 200, 100, 240, 180); x, y, a, b = g.extents[3]; check(at + 'small menu movie: shape', abs((a * w / 640) / (b * h / 480) - 240 / 180) < .05 and (y, b) == (100, 180), g.extents[3]); check(at + 'small menu movie: centre', abs(x + a / 2 - 320) <= 1.5, g.extents[3])
    for w, h in ((1600, 1200), (1280, 960), (640, 480), (1280, 1024)):
        at = '%dx%d %s ' % (w, h, base); g = Game(w, h, base); g.extents[0] = (0, 0, 640, 480); g.slot('video/atvi.roq', 1, 5); g.vm(7, 0); g.calls = []; g.frame()
        check(at + 'shape and drawing untouched', g.extents[0] == (0, 0, 640, 480) and not {0x23, 0x50} & set(g.calls) and g.seen(), g.calls); check(at + 'position still cleared', g.d.r32(SLOT + 0x14c)[0] == 0)
        g.call(0x50, 1, 0, 0, 640, 480); check(at + 'menu movie untouched', g.extents[1] == (0, 0, 640, 480))
    # the engine's data is not what we expect: nothing is written, the movie is still seen
    junk = [None, 'video/atvi', 'music/atvi.roq', 'video/' + 'a' * 80 + '.roq', 'v', 'vid.roq', 'VIDEO\\x.wav']
    for name in junk:
        g = Game(5120, 1440, base); g.d.w32(SLOT + 0x14c, 123); g.extents[0] = (0, 0, 640, 480); g.slot(name)
        if name is None: g.d.mu.mem_write(SLOT, b'\xff' * 0x140)
        g.vm(7, 0); g.frame(); check('unknown data %s: nothing written, seen' % name, g.d.r32(SLOT + 0x14c)[0] == 123 and g.seen() and not g.log and g.extents[0] == (0, 0, 640, 480), g.log)
    g = Game(5120, 1440, base, slot=False); g.slot('video/atvi.roq', 1, 123); g.extents[0] = (0, 0, 640, 480); g.vm(7, 0); g.frame(); check('memory not usable: left alone, seen', g.d.r32(SLOT + 0x14c)[0] == 123 and g.seen() and not g.log)
    g = Game(5120, 1440, base); g.slot('VIDEO/ATVI.ROQ', 1, 7); g.vm(7, 0); check('capital letters', g.d.r32(SLOT + 0x14c)[0] == 0)
    g = Game(5120, 1440, base); g.slot('video/a.roq', 1, 7); g.vm(7, 0); g.d.w32(SLOT + 0x14c, 7); g.vm(7, 1); check('another menu: position kept', g.d.r32(SLOT + 0x14c)[0] == 7)
    # never seen: said so once
    g = Game(5120, 1440, base); g.slot('video/a.bik'); g.vm(7, 0)
    for k in range(60): g.clock += 260; g.front = {}; g.vm(6)
    check('not seen: noted once', g.log.decode().count('Movie not seen on the screen') == 1, g.log)
# the DLL's own answers and requests stay the same as in the original
if STOCK:
    count, menus, flags, full = (0x401be440, 0x401e5140, 0x4c, 0xc0) if UO else (0x401bd36c, 0x4021a460, 0x48, 0xbc)
    for base in (None, 0x42000000):
        for shown, whole, want in ((0, 1, 0), (4, 0, 0), (4, 1, 1)):
            got = []
            for path, sym in ((STOCK, None), (P, SYM)):
                d = DLL(path, sym, base); d.handler = lambda a: 0; d.mu.mem_map(SLOT & ~0xfff, 0x2000); d.windows(*MODS, {}); d.call(d.exp['dllEntry'], STUB)
                m = d.alloc(bytes(0x400)); d.w32(m + flags, shown); d.w32(m + full, whole); d.w32(d.a(count), 1); d.w32(d.a(menus), m); got.append(d.call(d.exp['vmMain'], 6))
            check('full screen answer %d %d' % (shown, whole), got == [want] * 2, got)
        for menu in (0, 1, 2, 5):
            got = []
            for path, sym in ((STOCK, None), (P, SYM)):
                d = DLL(path, sym, base); d.mu.mem_map(SLOT & ~0xfff, 0x2000); d.windows(*MODS, {}); asked = []; d.handler = lambda a: asked.append(a[0]) or 0
                d.call(d.exp['dllEntry'], STUB); d.w32(d.a(COUNT), 1); r = d.call(d.exp['vmMain'], 7, menu); got.append((r, asked))
            check('open menu %d' % menu, got[0] == got[1], got)
print(n, 'checks,', bad, 'failed')
sys.exit(bad > 0)
