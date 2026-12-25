# What the menu DLL does with the window, scaling and settings at game start, with stand-ins for Windows and the engine.
#   python test_window.py <folder with the patched DLLs and .sym files>
import os, sys
from emu import *
P = os.path.join(sys.argv[1], 'uo_uix86.dll'); n = bad = 0
def check(what, ok, extra=''):
    global n, bad; n += 1
    if not ok: bad += 1; print('FAIL', what, str(extra)[:400])
class Run:
    """One game process. The engine loads the DLL again after vid_restart; cvars and awareness stay."""
    def __init__(s, cv, preset=(5120, 1440, 0), aware=True, scale=1.25, desktop=(5120, 1440), screen=None, base=None):
        s.cv = dict(cg_fov='80'); s.cv.update(cv); s.preset, s.aware, s.scale, s.desktop, s.base = preset, aware, scale, desktop, base
        s.starts = 0; s.style = 0x14ca0000; s.moved = []; s.log = b''; s.screen = screen or desktop; s.commands = []
        while s.starts < 6:
            s.commands = []; s.load()
            if not any('vid_restart' in c for c in s.commands): break
    def load(s):
        s.starts += 1; d = s.d = DLL(P, P[:-4] + '.sym', s.base); text = lambda p: bytes(d.mu.mem_read(p, 400)).split(b'\0')[0].decode()
        d.w32(d.sym['uw_preset'] + 16, *s.preset); s.clock = 1000
        def engine(a):
            if a[0] == 0x33: d.w32(a[1] + 0x84, *s.screen)
            elif a[0] == 7: s.cv[text(a[1])] = text(a[2])
            elif a[0] == 8: return fi(float(s.cv.get(text(a[1]), 0)))
            elif a[0] == 0x10: assert a[1] == 2; s.commands.append(text(a[2]))
        def rect(w, p): d.w32(p, 0, 0, *s.screen); return 1
        def setlong(w, i, v): s.style = v; return 1
        def aware(): s.aware = True; return 1
        def tick(): s.clock += 3000; return s.clock
        def mode(a, b, p): d.w32(p + 108, *s.desktop); d.w32(p + 120, 240); return 1
        def write(f, p, c, done, o): s.log += bytes(d.mu.mem_read(p, c)); return 1
        def name(m, p, c): d.mu.mem_write(p, b'C:\\Game\\CoDUOSP.exe\0'); return 19
        d.windows(0x4002b058, 0x4002b054, dict(
            EnumThreadWindows=(3, bytes.fromhex('8b442408ff74240c6a77ffd0b801000000c20c00')), GetWindowRect=(2, rect), GetClientRect=(2, rect), IsWindowVisible=(1, lambda w: w == 0x77),
            GetWindowLongA=(2, lambda w, i: s.style), SetWindowLongA=(3, setlong), SetWindowPos=(7, lambda *a: s.moved.append(a) or 1), GetSystemMetrics=(1, lambda i: int(s.desktop[i] / (1 if s.aware else s.scale))),
            EnumDisplaySettingsA=(3, mode), IsProcessDPIAware=(0, lambda: s.aware), SetProcessDPIAware=(0, aware), GetCurrentThreadId=(0, lambda: 5), GetTickCount=(0, tick),
            CreateFileA=(7, lambda *a: 9), WriteFile=(5, write), CloseHandle=(1, lambda h: 1), GetModuleFileNameA=(3, name), GetEnvironmentVariableA=(3, lambda *a: s.starts > 1), SetEnvironmentVariableA=(2, lambda *a: 1),
            GetLocalTime=(1, lambda p: 0)))
        d.handler = engine; d.call(d.exp['dllEntry'], STUB); sysp = d.r32(d.a(0x4003aa58))[0]
        d.call(sysp, 0x33, d.alloc(bytes(0x4000)))
        for k in range(6): d.call(sysp, 0x23, 0., 0., 100., 100., 0., 0., 1., 1., 7)
    def video(s): return ' '.join(s.cv.get(k, '-') for k in ('r_mode', 'r_customwidth', 'r_customheight', 'r_fullscreen'))
good = dict(r_mode='-1', r_customwidth='5120', r_customheight='1440', r_fullscreen='1')
default = dict(r_mode='3', r_customwidth='1600', r_customheight='1024', r_fullscreen='1')
for base in (None, 0x42000000):
    r = Run(good, base=base); check('all in place: nothing is changed', r.starts == 1 and r.video() == '-1 5120 1440 1' and not r.moved and r.style == 0x14ca0000)
    log = r.log.decode()
    for line in ('Game width = 5120', 'Game height = 1440', 'r_mode = -1', 'Window width = 5120', 'Picture height = 1440', 'Refresh rate = 240', 'cg_fov = 80', 'After 5 seconds in the menu:'): check('log: ' + line, line + '\r\n' in log, log)
    check('one later look only', log.count('After 5') == 1)
    r = Run(default, base=base); check('settings missing: set, one restart', r.starts == 2 and r.video() == '-1 5120 1440 1' and r.cv['r_ignorehwgamma'] == '1', (r.starts, r.video()))
    r = Run(dict(good, r_mode='8'), base=base); check('mode picked in the menu is kept', r.starts == 1 and r.video() == '8 5120 1440 1')
    r = Run(good, aware=False, base=base); check('scaling still on: switched off, one restart', r.starts == 2 and r.aware and r.video() == '-1 5120 1440 1', r.starts)
    r = Run(good, aware=False, scale=1, base=base); check('100% scaling: no restart', r.starts == 1 and r.video() == '-1 5120 1440 1', r.starts)
    r = Run(default, aware=False, base=base); check('both: still one restart', r.starts == 2 and r.aware and r.video() == '-1 5120 1440 1', r.starts)
    r = Run(default, preset=(0, 0, 0), aware=False, base=base); check('no preset: only looks', r.starts == 1 and r.video() == '3 1600 1024 1')
    r = Run(dict(default, uw_tried='1'), base=base); check('never twice', r.starts == 1 and r.video() == '3 1600 1024 1')
    bl = dict(good, r_fullscreen='0')
    r = Run(bl, preset=(5120, 1440, 1), base=base); check('borderless: frame off, whole screen', r.style & 0xcf0000 == 0 and r.style & 0x80000000 and r.moved and r.moved[0][2:6] == (0, 0, 5120, 1440), (hex(r.style), r.moved))
    r = Run(bl, base=base); check('window without the option keeps its frame', not r.moved)
    r = Run(good, preset=(5120, 1440, 1), base=base); check('real fullscreen is left alone', not r.moved)
    r = Run(dict(bl, r_customwidth='3440'), preset=(3440, 1440, 1), screen=(3440, 1440), base=base); check('smaller than the screen: normal window', not r.moved)
    r = Run(default, preset=(5120, 1440, 1), base=base); check('borderless from the defaults', r.starts == 2 and r.video() == '-1 5120 1440 0' and r.moved, r.video())
    # the memory pool: raised for the next start, this run's own value remembered, also over a video restart
    r = Run(dict(good, com_hunkmegs='128'), base=base); check('pool raised, run value kept', (r.cv['com_hunkmegs'], r.cv['uw_pool'], r.starts) == ('256', '128', 1), r.cv); check('pool logged', 'Memory pool = 128' in r.log.decode() and 'from the next start = 256' in r.log.decode())
    r = Run(dict(default, com_hunkmegs='128'), base=base); check('the same with a restart', (r.cv['com_hunkmegs'], r.cv['uw_pool'], r.starts) == ('256', '128', 2), r.cv)
    for v in ('256', '512'): r = Run(dict(good, com_hunkmegs=v), base=base); check('pool of ' + v + ' stays', (r.cv['com_hunkmegs'], r.cv['uw_pool']) == (v, v), r.cv)
    r = Run(dict(good, com_hunkmegs='128'), preset=(0, 0, 0), base=base); check('no preset: pool only noted', (r.cv['com_hunkmegs'], r.cv['uw_pool']) == ('128', '128'), r.cv)
    r = Run(good, base=base); check('no such setting: none is made', 'com_hunkmegs' not in r.cv and r.cv['uw_pool'] == '128', r.cv)
print(n, 'checks,', bad, 'failed')
sys.exit(bad > 0)
