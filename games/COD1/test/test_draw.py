# Compares the drawing requests of the patched DLLs with numbers worked out here from the 640x480 layout.
#   python test_draw.py <stock folder> <build folder> [folder with fontImage_NN.dat]
import math, os, sys
from emu import *
stock, built = sys.argv[1:3]; fonts = sys.argv[3] if len(sys.argv) > 3 else None
SIZES = [(640, 480), (1280, 1024), (1920, 1080), (2560, 1080), (3440, 1440), (3840, 1600), (5120, 1600), (5120, 1440), (3840, 1080), (7680, 2160), (2560, 720)]
n = bad = 0
def check(what, ok, extra=''):
    global n, bad; n += 1
    if not ok: bad += 1; print('FAIL', what, extra)
def near(a, b, tol=0.02): return len(a) == len(b) and all(abs(x - y) <= tol for x, y in zip(a, b))
def cg(path, sym, w, h, base=None):
    d = DLL(path, sym, base); d.log = []; d.pics = []; d.scenes = []; d.quads = []; d.other = []
    def eng(a):
        c = a[0]
        if c == 0x50: d.w32(a[1] + 0x84, w, h)
        elif c in (0x4b, 0x4c, 0x4d): d.pics.append((c, [ff(x) for x in a[1:5]], [ff(x) for x in a[5:9]], a[9], a[10:12] if c == 0x4c else ()))
        elif c == 0x4e: d.quads.append((d.rf(a[1], 8), a[2], a[3]))
        elif c == 0x47: d.scenes.append(d.r32(a[1], 20))
        elif c == 0x37: d.other.append(a[:10])
        elif c == 0x31: return 777
        return 5
    d.handler = eng
    d.call(d.exp['dllEntry'], STUB)
    G = d.a(0x300fe900); d.call(d.a(0x30022fd0), G)
    d.wf(d.a(0x300fe9a0), w / 640, h / 480)         # what the DLL's own init computes from the same record
    d.w32(d.a(0x301016d0), 4242); d.wf(d.a(0x3010ab08), 1.0)
    d.w32(d.a(0x30125724), 0, 0, w, h); return d
def run(d, f, *a, **r):
    d.pics.clear(); d.quads.clear(); d.scenes.clear(); d.other.clear(); d.call(d.a(f) if f < 0x31000000 and f >= 0x30000000 and f < 0x30274000 else f, *a, **r); return d.pics, d.quads
P = os.path.join(built, 'cgamex86.patched.dll'); SY = os.path.join(built, 'cgamex86.sym'); O = os.path.join(stock, 'cgamex86.dll')
def expect(x, y, ww, hh, w, h, side=0):
    """Independent rule: one 640x480 unit is height/480 pixels both ways, centred, or tied to a side."""
    u = h / 480 if w * 3 > h * 4 else w / 640; pad = max(0, w - 640 * u)
    left = {0: pad / 2, -1: 0, 1: pad}[side] if w * 3 > h * 4 else 0
    return [left + x * u, y * h / 480, ww * u, hh * h / 480]
small = cg(O, None, 640, 480)
for base in (None, 0x20000000):
  for w, h in SIZES:
    tag = '%dx%d%s' % (w, h, ' moved' if base else ''); p = cg(P, SY, w, h, base); o = cg(O, None, w, h); wide = w * 3 > h * 4
    for r in ((0, 0, 640, 480), (0, 0, 640, 60), (0, 434, 640, 46)):
        q = run(p, 0x30012200, *map(float, r), 7)[0]; check(tag + ' full width picture', near(q[0][1], [0, r[1] * h / 480, w, r[3] * h / 480]), q)
        q = run(p, 0x30011c40, *map(float, r), 0)[0]; check(tag + ' full width fill', near(q[0][1], [0, r[1] * h / 480, w, r[3] * h / 480]), q)
    for r in ((100, 434.375, 40, 40), (300, 325, 40, 40), (557.5, 421, 80, 40), (-25, 345, 160, 160), (0, 0, 320, 480), (320, 240, 1, 1)):
        q = run(p, 0x30012200, *map(float, r), 7)[0]; check(tag + ' picture', len(q) == 1 and near(q[0][1], expect(*r, w, h)) and q[0][3] == 7 and near(q[0][2], [0, 0, 1, 1]), (r, q))
    # rotated pictures (compass pointers, vehicle icon): the stock 640x480 result, enlarged evenly
    for ang in (0, 30, 90, 217):
        for r in ((60.0, 395.0, 40.0, 20.0), (47.0, 417.0, 16.0, 16.0)):
            q = run(p, 0x30012260, *r, float(ang), edx=9)[1]; ref = run(o if not wide else small, 0x30012260, *r, float(ang), edx=9)[1][0][0]
            v = [expect(c, 0, 0, 0, w, h)[0] if k % 2 == 0 else c * h / 480 for k, c in enumerate(ref)] if wide else ref
            check(tag + ' rotated picture %d' % ang, len(q) == 1 and near(q[0][0], v, 0.05), (q, v))
            if wide and r[2] == r[3]:
                a = q[0][0]; side = r[2] * h / 480
                check(tag + ' rotated picture is square', all(abs(math.hypot(a[k] - a[(k + 2) % 8], a[k + 1] - a[(k + 3) % 8]) - side) < 0.05 for k in (0, 2, 4, 6)), a)
    # damage direction marker: a quad turned about a point
    shape = p.alloc(struct.pack('<8f', -20, -50, 20, -50, 20, -20, -20, -20)); so = o.alloc(struct.pack('<8f', -20, -50, 20, -50, 20, -20, -20, -20))
    for ang in (0, 45, 90):
        q = run(p, 0x30012420, 320.0, 240.0, 0x30052f3c, float(ang), 9, edx=shape)[1]; c, s_ = math.cos(math.radians(ang)), math.sin(math.radians(ang)); u = h / 480
        v = []
        for a, b in ((-20, -50), (20, -50), (20, -20), (-20, -20)): v += [w / 2 + u * (a * c - b * s_), h / 2 + u * (a * s_ + b * c)]
        if wide or w * 3 == h * 4: check(tag + ' direction marker %d' % ang, len(q) == 1 and near(q[0][0], v, 0.05), (q, v))
        else: check(tag + ' direction marker same as stock', near(q[0][0], run(o, 0x30012420, 320.0, 240.0, 0x30052f3c, float(ang), 9, edx=so)[1][0][0]))
    # field of view, through the game's own code and the scene request
    for fov, vs in ((80.0, 100), (65.0, 100), (30.0, 100), (15.0, 100)):
        p.w32(p.a(0x30125724), *([0] * 20)); p.w32(p.a(0x30125724), 0, 0, w, h); p.wf(p.a(0x30125734), fov, math.degrees(2 * math.atan(math.tan(math.radians(fov / 2)) * h / w)))
        p.pics.clear(); p.scenes.clear(); p.call(p.a(0x30022d70), p.a(0x30125724)); sc = p.scenes[0]
        t = math.tan(math.radians(fov / 2)); vy = 2 * math.degrees(math.atan(t * .75 if wide else t * h / w)); vx = 2 * math.degrees(math.atan(t * .75 * w / h if wide else t))
        check(tag + ' fov %g' % fov, near([ff(sc[4]), ff(sc[5])], [vx, vy], 0.002) and list(sc[:4]) == [0, 0, w, h], ([ff(sc[4]), ff(sc[5])], vx, vy))
        check(tag + ' live fov', near(p.rf(p.a(0x30125734), 2), [fov, vy], 0.002)); before = p.rf(p.a(0x30125738))[0]
        p.call(p.a(0x30022d70), p.a(0x30125724)); check(tag + ' same scene twice', abs(p.rf(p.a(0x30125738))[0] - before) < 1e-4)
    # tile border stays in real pixels
    q = run(p, 0x30012830 if 0 else p.sym['tile_pic'], 0.0, 10.0, 100.0, 50.0, 0.0, 0.0, 1.0, 1.0, 5)[0]; check(tag + ' border', near(q[0][1], [0, 10, 100, 50]))
    if not wide:
        for f, k in ((0x30012200, 7), (0x30011c40, 0)): check(tag + ' 4:3 identical to stock', run(p, f, 10.0, 20.0, 30.0, 40.0, k)[0] == run(o, f, 10.0, 20.0, 30.0, 40.0, k)[0])
print(n, 'checks,', bad, 'failed'); sys.exit(bad > 0)
