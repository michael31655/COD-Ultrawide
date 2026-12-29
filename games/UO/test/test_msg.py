# Messages, bold messages and subtitles, for COD (2003) and United Offensive.
# The game DLL's own functions send and draw the texts; the engine is a stand-in with a clock.
#   python test_msg.py <stock folder> <build folder> <folder with fontImage_NN.dat>
import math, os, re, sys
from emu import *
stock, built, fonts = sys.argv[1:4]; n = bad = 0
UO = os.path.exists(os.path.join(built, 'uo_cgamex86.sym'))
FILE = 'uo_cgamex86' if UO else 'cgamex86'
A = dict(ptr=0x3006e980, gl=0x3024b6a0, xs=0x3024b740, ys=0x3024b744, alpha=0x302587a8, subs=0x3025172c, comp=0x3027b2c8, dead=0x30275f6c, view=0x30275eb0, weapon=0x30275df0, side=0x114,
         msg=0x30020510, bold=0x30020530, draw=(0x30012860, 0x30012920, 0x30012a40), width=(0x30256eec, 0x3027b08c)) if UO else \
    dict(ptr=0x300657e8, gl=0x300fe900, xs=0x300fe9a0, ys=0x300fe9a4, alpha=0x3010ab08, subs=0x3010402c, comp=0x3012a948, dead=0x301257e0, view=0x30125724, weapon=0x30125668, side=0xf4,
         msg=0x30019150, bold=0x30019170, draw=(0x30010f40, 0x30011000, 0x30011140), width=(0x3010948c, 0x3012a70c))
DAT = {k: open(os.path.join(fonts, 'fontImage_%d.dat' % k), 'rb').read() for k in (12, 16, 18, 24, 30, 32)}
NAMES = {12: 'fonts/smallFont', 16: 'fonts/normalFont', 18: 'fonts/consoleFont', 24: 'fonts/bigFont', 30: 'fonts/boldFont', 32: 'fonts/extraBigFont'}
G = {k: ([struct.unpack_from('<2i3f2i4fi32s', d, 80 * c) for c in range(256)], struct.unpack_from('<f', d, 80 * 256)[0]) for k, d in DAT.items()}
def check(what, ok, extra=''):
    global n, bad; n += 1
    if not ok: bad += 1; print('FAIL', what, str(extra)[:400])
def pick(font, s):
    if s <= .25: return 12
    if font == 4: return 16 if s < .4 else 30
    return 32 if s >= .55 else 24 if s >= .4 else 16
def plain(s): return re.sub(r'\^\d', '', s)
def adv(k, s): return sum(G[k][0][ord(c)][4] for c in plain(s)) * G[k][1]
class Game(DLL):
    def __init__(s, w, h, patched=True, base=None):
        p = os.path.join(built, FILE + ('.dll' if UO else '.patched.dll')) if patched else os.path.join(stock, FILE + '.dll')
        super().__init__(p, os.path.join(built, FILE + '.sym') if patched else None, base)
        s.w, s.h, s.now, s.ev, s.words = w, h, 100000, [], {}; s.known = (0x36,); s.handler = s.engine
        s.call(s.exp['dllEntry'], STUB); s.sys = s.r32(s.a(A['ptr']))[0]
        s.call(s.sys, 0x50, s.a(A['gl'])); s.wf(s.a(A['xs']), w / 640, h / 480)
        for k in DAT: s.call(s.sys, 0x34, s.t(NAMES[k]), k, s.alloc(bytes(20616)), 0)
        s.wf(s.a(A['alpha']), 1.0); s.wf(s.a(A['comp']), 1.0); s.w32(s.a(A['dead']), 0); s.w32(s.a(A['subs']), 1); s.w32(s.a(A['width'][0]), 70); s.w32(s.a(A['width'][1]), 60); s.color = None; s.cv = {}; s.argv = []; s.known = (); s.ev.clear()
    def t(s, x): return s.alloc((x if isinstance(x, bytes) else x.encode('latin1')) + b'\0')
    def string(s, p): b = bytes(s.mu.mem_read(p, 2500)); return b[:b.index(0)].decode('latin1')
    def engine(s, a):
        c = a[0]
        if c == 5: return s.now
        if c == 0x50: s.w32(a[1] + 0x84, s.w, s.h)
        elif c == 0x34: s.mu.mem_write(a[3], DAT[a[2]])
        elif c == 0x31: return 777
        elif c == 0x39: x = s.words.get(s.string(a[1])); return s.t(x) if x else 0
        elif c == 0x35: x = s.string(a[1]); k = pick(a[2], ff(a[3]) * s.h / 480); return int(adv(k, x) * ff(a[3]))
        elif c == 0x4a: s.color = s.rf(a[1], 4) if a[1] else None
        elif c == 0x4b: s.ev.append(('pic', [ff(x) for x in a[1:5]], [ff(x) for x in a[5:9]], s.color))
        elif c == 0x4d: s.ev.append(('rot', [ff(x) for x in a[1:5]]))
        elif c == 0xa: v = s.cv.get(s.string(a[1]), '').encode()[:a[3] - 1] + b'\0'; s.mu.mem_write(a[2], v)
        elif c == 0xc: s.mu.mem_write(a[2], (s.argv[a[1]] if a[1] < len(s.argv) else '').encode() + b'\0')
        elif c in (0xf9, 0xfb): s.ev.append(('command', c, a[1], s.string(a[2])))
        elif c == 0x37: s.ev.append(('text', s.string(a[6])))
        elif c in (2, 3, 4): s.ev.append(('left', c, s.string(a[1]), a[2:4] if c == 4 else a[2:3]))
        elif c in (0x1c, 0x1d, 0x1e, 0x1f): s.ev.append(('list', c, a[1], a[2], round(ff(a[3]), 3)))
        elif c in s.known: pass
        else: raise AssertionError('the engine was sent request 0x%x, which this test does not know' % c)
        return 0
    def say(s, kind, text, ms=4000):
        s.ev.clear(); p = s.t(text)
        if kind == 2: s.call(s.sys, 4, p, ms, 80)
        else: s.call(s.a(A['bold' if kind else 'msg']), ecx=p)
        return list(s.ev)
    def draw(s, kind): s.ev.clear(); s.call(s.a(A['draw'][kind])); return list(s.ev)
def want(g, kind, rows, alpha=1.0):
    """Glyphs for rows [(text, color)], newest first, worked out from the 640x480 layout at 4:3 of the same height."""
    u = g.h / 480; w43 = 640 * u; pad = (g.w - w43) / 2; out = []
    X, Y, size, font = ((6, 357, .25, 0), (320, 176, 1 / 3, 4), (135, 425, .25, 0))[kind]; k = pick(font, size * u); step = (12, 16, 12)[kind]
    for r, text in enumerate(rows):
        x = (X * u if kind == 0 else X * u + pad) - (adv(k, text) * size * u / 2 if kind == 1 else 0); y = (Y - step * r) * u
        for dark in (1, 0):
            xx, yy, col = x + dark * u, y + dark * u, (1, 1, 1); j = 0
            while j < len(text):
                if text[j] == '^' and text[j + 1:j + 2].isdigit(): v = int(text[j + 1]) & 7; col = ((0,0,0),(1,0,0),(0,1,0),(1,1,0),(0,0,1),(0,1,1),(1,0,1),(1,1,1))[v]; j += 2; continue
                q = G[k][0][ord(text[j])]; m = size * G[k][1] * u
                if q[5] > 0 and q[6] > 0 and text[j] != ' ': out.append(([xx + q[3] * m, yy - q[2] * m, q[5] * m, q[6] * m], (*((0, 0, 0) if dark else col), alpha)))
                xx += q[4] * m; j += 1
    return out
def same(ev, w):
    p = [e for e in ev if e[0] == 'pic']
    return len(p) == len(w) and all(all(abs(a - b) < .06 for a, b in zip(e[1], q[0])) and all(abs(a - b) < .01 for a, b in zip(e[3], q[1])) for e, q in zip(p, w))
LONG = "All right, listen up. Private Martin, you're on the obstacle course and doing weapons training today."
CUT = ["weapons training today.", "All right, listen up. Private Martin, you're on the obstacle course and doing"]
LONG2 = "The number of rounds in your weapon and the number of rounds you are carrying are displayed in the lower right corner of your HUD. Keep tabs on it, soldier!"
CUT2 = ["are displayed in the lower right corner of your HUD. Keep tabs on it, soldier!", "The number of rounds in your weapon and the number of rounds you are carrying"]
for w, h, base in ((5120, 1440, None), (3840, 1080, None), (7680, 2160, None), (3440, 1440, None), (2560, 1080, None), (2560, 720, None), (5120, 1440, 0x20000000)):
    tag = '%dx%d%s' % (w, h, ' moved' if base else '')
    def new(): return Game(w, h, base=base)
    # the three kinds, with the line breaks seen in screenshots of the unchanged drawing
    for kind, text, rows, req in ((0, '^2Objectives updated.', ['^2Objectives updated.'], ('list', 0x1c, 6, 357, 1.0)), (0, 'Picked up ammo for the M1A1 Carbine', None, ('list', 0x1c, 6, 357, 1.0)),
            (1, 'Press [Tab] to check your current objective.', None, ('list', 0x1d, 320, 180, 1.0)), (2, LONG, CUT, ('list', 0x1f, 135, 425, 1.0)), (2, LONG2, CUT2, ('list', 0x1f, 135, 425, 1.0))):
        g = new(); check(tag + ' kept here', g.say(kind, text) == [], g.ev); e = g.draw(kind)
        check(tag + ' drawn %d %s' % (kind, text[:12]), same(e, want(g, kind, rows or [text])), e[:2]); check(tag + ' engine list still asked', [x for x in e if x[0] != 'pic'] == [req], [x for x in e if x[0] != 'pic'])
        for other in range(3):
            if other != kind: check(tag + ' only in its own list', not [x for x in g.draw(other) if x[0] == 'pic'])
    # time and fading
    for kind, life in ((0, 5000), (1, 8000), (2, 4000)):
        g = new(); g.say(kind, 'Hello there'); t0 = g.now
        for dt, a in ((life - 500, 1.0), (life - 250, .5), (life - 50, .1)): g.now = t0 + dt; check(tag + ' fade %d %d' % (kind, dt), same(g.draw(kind), want(g, kind, ['Hello there'], a)), g.ev[:2])
        g.now = t0 + life; check(tag + ' gone', not [x for x in g.draw(kind) if x[0] == 'pic']); g.now = t0 + 100; check(tag + ' stays gone', not [x for x in g.draw(kind) if x[0] == 'pic'])
    # several at once: newest at the bottom, limits, a short one between long ones
    g = new(); [g.say(0, 'Line %d' % k) for k in range(12)]; check(tag + ' four messages at most', same(g.draw(0), want(g, 0, ['Line 11', 'Line 10', 'Line 9', 'Line 8'])))
    g = new(); g.say(2, 'first', 9000); g.say(2, 'second', 1000); g.say(2, 'third', 9000); g.now += 1500; check(tag + ' expired line closes up', same(g.draw(2), want(g, 2, ['third', 'first'])))
    # clock starting over, alpha from the game
    g = new(); g.say(0, 'Hello'); g.now = 5; check(tag + ' clock went back', not [x for x in g.draw(0) if x[0] == 'pic'])
    g = new(); g.say(2, 'Hello'); g.wf(g.a(A['alpha']), .25); check(tag + ' game alpha', same(g.draw(2), want(g, 2, ['Hello'], .25)))
    g = new(); g.say(2, 'Hello'); g.w32(g.a(A['subs']), 0); check(tag + ' subtitles switched off', g.draw(2) == [])
    # colors carry over a line break, both kinds of line break, trailing break, long word, special letters
    for text, rows in (('^1Red one\nstill red ^7white\\nwhite', ['^7white', '^1still red ^7white', '^1Red one']), ('Nice shot. \\n', ['Nice shot.']), ('A\n\nB', ['B', '', 'A']), ('We\'ve got \x91em! Stra\xdfe', None),
            ('x' * 100, ['x' * 20, 'x' * 80]), ('y' * 80, None), ('y' * 80 + ' z', ['z', 'y' * 80]), ('100^', None), (' '.join(['word'] * 90), None if False else [' '.join(['word'] * k) for k in (10, 16, 16, 16, 16, 16)])):
        g = new(); g.say(2, text); check(tag + ' text %r' % text[:20], same(g.draw(2), want(g, 2, rows or [text])), [x for x in g.ev if x[0] != 'pic'])
    # names of texts
    g = new(); g.words['SUBTITLE_SPOTTER_LINE66'] = 'Tank ahead!'; check(tag + ' name translated', g.say(2, 'SUBTITLE_SPOTTER_LINE66') == [] and same(g.draw(2), want(g, 2, ['Tank ahead!'])))
    # left to the engine
    for kind, text in ((2, 'SUBTITLE_UNKNOWN_1'), (0, 'Press [{+activate}] now'), (1, 'odd \x15 text')):
        g = new(); e = g.say(kind, text); check(tag + ' left to the engine', len(e) == 1 and e[0][:3] == ('left', (2, 3, 4)[kind], text) and e[0][3] == ((70,), (60,), (4000, 80))[kind], e); check(tag + ' and not drawn twice', not [x for x in g.draw(kind) if x[0] == 'pic'])
    # a font the DLL never loaded: the engine draws the line instead of losing it
    g = new(); g.say(0, 'Hello'); f = g.sym['fonts']; g.w32(f, *[0] * 6); check(tag + ' unknown font', [x for x in g.draw(0) if x[0] in ('pic', 'text')] == [('text', 'Hello')], g.ev)
# the picture for a save by hand: left out only when it would not fit
PICTURE = 'screenshotJPEG savegame '; COMMANDS = 0x30027f70 if UO else 0x300206d0
for w, h, pool, drawn in ((5120, 1440, '128', 0), (5120, 1440, '256', 1), (5120, 1440, '', 0), (7680, 2160, '128', 0), (7680, 2160, '256', 1), (7680, 2160, '512', 1), (3440, 1440, '128', 0), (3440, 1440, '256', 1),
        (2560, 1440, '128', 0), (1920, 1080, '128', 1), (1920, 1080, '', 1), (1600, 1200, '128', 1), (1024, 768, '128', 1), (640, 480, '', 1)):
    for base in (None, 0x20000000):
        g = Game(w, h, base=base); g.cv['uw_pool'] = pool; tag = 'save picture %dx%d pool %s' % (w, h, pool); num = 0xfb if UO else 0xf9
        g.call(g.sys, num, 0, g.t(PICTURE + 'x')); check(tag, g.ev == ([('command', num, 0, PICTURE + 'x')] if drawn else []), g.ev)
        # the same through the game DLL's own console command, as the game sends it after a save by hand
        g.ev.clear(); g.argv = ['saveshot', 'save/training-1']; g.call(g.a(COMMANDS)); check(tag + ' from the game', g.ev == ([('command', num, 0, PICTURE + 'save/training-1')] if drawn else []), g.ev)
        o = Game(w, h, False, base); o.argv = g.argv; o.call(o.a(COMMANDS)); check(tag + ' stock sends it always', o.ev == [('command', num, 0, PICTURE + 'save/training-1')], o.ev)
        g.ev.clear(); g.call(g.sys, num, 0, g.t('screenshotJPEG')); g.call(g.sys, num, 0, g.t('savegame quicksave')); check(tag + ' other commands pass', [e[3] for e in g.ev] == ['screenshotJPEG', 'savegame quicksave'], g.ev)
# 4:3 and narrower: everything goes to the engine untouched
for w, h in ((1024, 768), (1600, 1200), (1280, 1024)):
    g, o = Game(w, h), Game(w, h, False)
    for kind, text in ((0, '^2Objectives updated.'), (1, 'Press [Tab]')): check('%dx%d same as stock' % (w, h), g.say(kind, text) == o.say(kind, text) != [] and g.draw(kind) == o.draw(kind) != [], g.ev)
    g.ev.clear(); g.call(g.sys, 4, g.t('Hello'), 3000, 80); check('%dx%d subtitle to the engine' % (w, h), g.ev == [('left', 4, 'Hello', (3000, 80))], g.ev); check('%dx%d list same' % (w, h), g.draw(2) == o.draw(2) != [])
print(n, 'checks,', bad, 'failed'); sys.exit(bad > 0)
