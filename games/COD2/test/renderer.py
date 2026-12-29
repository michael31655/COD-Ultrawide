# Runs the renderer's own ratio and model-detail code, from a stock and a patched copy, in an emulator.
# No game process, window, Steam or graphics code runs. Needs: pip install unicorn pefile
# usage: renderer.py <stock gfx_d3d_x86_s.dll> <patched copy> <width of ratio> <height of ratio>
import sys, struct, math, pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE
from unicorn.x86_const import *
stock, patched, rw, rh = sys.argv[1], sys.argv[2], int(sys.argv[3]), int(sys.argv[4])
BASE, STACK, DATA, API = 0x10000000, 0x200000, 0x300000, 0x400000
MONITORINFO, CLIENT = API + 0x100, API + 0x200
fail = count = 0
def check(name, ok):
    global fail, count
    count += 1; fail += not ok
    print('%s  %s' % ('ok  ' if ok else 'FAIL', name))
def near(a, b, e=2e-6): return abs(a - b) <= e * max(1, abs(b))

class Renderer:
    def __init__(self, path):
        pe = pefile.PE(path); image = pe.get_memory_mapped_image()
        self.base = B = pe.OPTIONAL_HEADER.ImageBase; self.move = B - BASE
        self.u = u = Uc(UC_ARCH_X86, UC_MODE_32)
        u.mem_map(B, 0x800000); u.mem_write(B, bytes(image))
        for a in (STACK, DATA, API): u.mem_map(a, 0x10000)
        self.monitor = (0, 0)
        u.mem_write(API, b'\xc3' * 0x1000)
        self.w32(self.move + 0x1010C1D4, MONITORINFO)              # GetMonitorInfoA import
        self.w32(self.move + 0x101D1BF4, DATA + 0x100); self.w32(DATA + 0x100, DATA + 0x200)
        self.w32(DATA + 0x200 + 0x3C, CLIENT)          # IDirect3D9::GetAdapterMonitor
        u.hook_add(UC_HOOK_CODE, self.api, begin=API, end=API + 0x1000)
    def w32(self, a, v): self.u.mem_write(a, struct.pack('<I', v))
    def f32(self, a): return struct.unpack('<f', self.u.mem_read(a, 4))[0]
    def api(self, u, addr, size, _):
        sp = u.reg_read(UC_X86_REG_ESP); ret, a, b = struct.unpack('<3I', u.mem_read(sp, 12))
        if addr == MONITORINFO: u.mem_write(b + 4, struct.pack('<4i', 0, 0, *self.monitor))
        u.reg_write(UC_X86_REG_EAX, 1); u.reg_write(UC_X86_REG_ESP, sp + 12); u.reg_write(UC_X86_REG_EIP, ret)
    def run(self, start, end):
        self.u.reg_write(UC_X86_REG_ESP, STACK + 0x8000); self.w32(STACK + 0x8000, end)
        self.u.emu_start(start, end, count=5000)
        assert self.u.reg_read(UC_X86_REG_EIP) == end
    # R_SetVidAspect(eax = window settings). Returns (picture ratio, pixel ratio), as handed to the EXE.
    def aspect(self, w, h, monitor=None, fullscreen=1, setting=0):
        self.monitor = monitor or (w, h)
        self.u.mem_write(DATA, struct.pack('<7I', 0, 60, fullscreen, 0, 0, w, h))
        self.w32(self.move + 0x101CE80C, DATA + 0x400); self.w32(DATA + 0x408, setting)   # r_aspectRatio
        self.u.reg_write(UC_X86_REG_EAX, DATA); self.run(self.move + 0x10011670, API + 0x800)
        return self.f32(self.move + 0x101D4CB8), self.f32(self.move + 0x101D4CBC)
    # Model-detail scale for a view this many degrees wide, with r_lodScale 1.
    def detail(self, fov):
        self.w32(self.move + 0x101CE690, DATA + 0x500); self.w32(self.move + 0x101CE628, DATA + 0x520)
        self.u.mem_write(DATA + 0x508, struct.pack('<f', 1)); self.u.mem_write(DATA + 0x528, struct.pack('<f', 0))
        self.u.mem_write(DATA + 0x600 + 0x10, struct.pack('<f', fov))
        self.u.reg_write(UC_X86_REG_ESI, DATA + 0x600); self.run(self.move + 0x10025B76, self.move + 0x10025BE2)
        return self.f32(self.move + 0x101D7E88)

a, b = open(stock, 'rb').read(), open(patched, 'rb').read()
pe, new = pefile.PE(stock), pefile.PE(patched)
fixups = {e.rva for blk in pe.DIRECTORY_ENTRY_BASERELOC for e in blk.entries if e.type}
check('new load address 0x40000000, away from the usual 0x10000000', new.OPTIONAL_HEADER.ImageBase == 0x40000000)
new.relocate_image(BASE); back = bytearray(new.__data__); back[0x154:0x158] = a[0x154:0x158]
diff = [i for i in range(len(a)) if a[i] != back[i]]
check('moved back by pefile, only the two numbers and the movie part differ (%d bytes)' % len(diff), len(a) == len(b) and diff and all(0x116F4 <= i < 0x116F8 or 0x19BF90 <= i < 0x19BF98 or 0x2F682 <= i < 0x2F686 or 0x10B500 <= i < 0x10B59A for i in diff))
check('no relocation touches them', not any(r in fixups for s, n in ((0x116F4, 4), (0x19BF90, 8), (0x2F682, 4), (0x10B500, 154)) for r in range(s - 3, s + n)))
text = pe.sections[0]
check('the movie part lies in unused zeros behind the code, inside its last page', not any(a[0x10B4F0:0x10C000]) and text.VirtualAddress + text.Misc_VirtualSize <= 0x10B500 and text.VirtualAddress + text.SizeOfRawData >= 0x10B59A)
check('file offset equals address for both', pe.get_offset_from_rva(0x116F4) == 0x116F4 and pe.get_offset_from_rva(0x19BF90) == 0x19BF90)

S, P, R = Renderer(stock), Renderer(patched), rw / rh
for w, h in ((640, 480), (1920, 1080), (3440, 1440), (5120, 1440), (3840, 1080), (7680, 2160), (2560, 720)):
    wide = 16 * h / w < 9.5
    s, p = S.aspect(w, h), P.aspect(w, h)
    want_s, want_p = (16 / 9, R) if wide else (4 / 3, 4 / 3)
    check('%dx%d stock: ratio %.4f, pixel shape %.4f' % (w, h, *s), near(s[0], want_s) and near(s[1], want_s * h / w))
    check('%dx%d patched: ratio %.4f, pixel shape %.4f' % (w, h, *p), near(p[0], want_p) and near(p[1], want_p * h / w))
p = P.aspect(5120, 1440, monitor=(4096, 1152)); check('5120x1440 on a desktop Windows reports as 4096x1152: %.4f' % p[0], near(p[0], R))
p = P.aspect(5120, 1440, fullscreen=0); check('5120x1440 window: %.4f' % p[0], near(p[0], R))
for setting, name, want in ((1, 'Standard 4:3', 4 / 3), (2, 'Wide 16:10', 1.6), (3, 'Wide 16:9', R)):
    p = P.aspect(5120, 1440, setting=setting); check('setting %s: %.4f' % (name, p[0]), near(p[0], want))
for fov in (80, 65, 30):                                   # cg_fov, given for a 4:3 screen
    half = math.tan(math.radians(fov / 2)) * .75
    fx = lambda r: math.degrees(2 * math.atan(half * r))
    s, p, u = S.detail(fx(16 / 9)), P.detail(fx(R)), S.detail(fx(R))
    check('view %d: detail scale stock 16:9 %.4f, patched %.4f, without the second number %.4f' % (fov, s, p, u),
          near(s, half * 16 / 9 / math.tan(math.radians(40)), 1e-5) and near(p, s, 1e-5) and near(u, s * R * 9 / 16, 1e-5))

# The movie command, run through the renderer's own handler. Stand-ins: the flush, the copy and the graphics card.
def movie(r, x, y, w, h, waiting):
    u, m, log = r.u, r.move, []
    u.mem_write(DATA + 0x3000, b"\xc3"); device, vt, screen = DATA + 0x1000, DATA + 0x1100, DATA + 0x1300
    r.w32(m + 0x101D1BF8, device); r.w32(device, vt); r.w32(vt + 0x8C, DATA + 0x3000); r.w32(m + 0x101D4824, screen)
    r.w32(m + 0x1070BFD0, waiting & 1); r.w32(m + 0x1070BFE0, waiting >> 1)
    cmd, at = DATA + 0x2000, DATA + 0x2100
    u.mem_write(cmd, struct.pack('<2H9i', 17, 0x28, x, y, w, h, 512, 256, 0x1234567, 0, 1)); r.w32(at, cmd)
    def ret(n):
        sp = u.reg_read(UC_X86_REG_ESP); to, = struct.unpack('<I', u.mem_read(sp, 4)); u.reg_write(UC_X86_REG_ESP, sp + 4 + n); u.reg_write(UC_X86_REG_EIP, to)
    def args(n): return struct.unpack('<%di' % n, u.mem_read(u.reg_read(UC_X86_REG_ESP) + 4, 4 * n))
    def hook(u, a, size, _):
        if a == m + 0x1003AD10:
            log.append(('flush',)); r.w32(m + 0x1070BFD0, 0); r.w32(m + 0x1070BFE0, 0)
            for reg in (UC_X86_REG_EAX, UC_X86_REG_ECX, UC_X86_REG_EDX): u.reg_write(reg, 0xDEAD)
            ret(0)
        elif a == DATA + 0x3000:
            d, s, rect, color = args(4); log.append(('black', d == device and s == screen, color & 0xffffffff) + struct.unpack('<4i', u.mem_read(rect, 16)))
            for reg in (UC_X86_REG_EAX, UC_X86_REG_ECX, UC_X86_REG_EDX): u.reg_write(reg, 0xDEAD)
            ret(16)
        elif a == m + 0x1002F510: log.append(('copy',) + args(5) + (u.reg_read(UC_X86_REG_ECX), u.reg_read(UC_X86_REG_EAX))); ret(0)
    hooks = [u.hook_add(UC_HOOK_CODE, hook, begin=b, end=b) for b in (m + 0x1003AD10, m + 0x1002F510, DATA + 0x3000)]
    keep = {UC_X86_REG_EBX: 0x11, UC_X86_REG_ESI: 0x22, UC_X86_REG_EDI: 0x33, UC_X86_REG_EBP: 0x44}
    for k, v in keep.items(): u.reg_write(k, v)
    r.w32(STACK + 0x8004, at); r.run(m + 0x1002F660, API + 0x800)
    for k in hooks: u.hook_del(k)
    good = all(u.reg_read(k) == v for k, v in keep.items()) and u.reg_read(UC_X86_REG_ESP) == STACK + 0x8004 and struct.unpack('<I', u.mem_read(at, 4))[0] == cmd + 0x28
    return log, good
for w, h in ((5120, 1440), (3840, 1080), (7680, 2160), (3440, 1440), (2560, 1080), (3840, 1600), (3840, 1200), (1920, 1080), (1366, 768)):
    for waiting in (0, 1, 2):
        s, ok1 = movie(S, 0, 0, w, h, waiting); p, ok2 = movie(P, 0, 0, w, h, waiting)
        check('%dx%d movie, original: stretched and no flush' % (w, h), ok1 and s == [('copy', 0, 0, w, h, 512, 256, 0x1234567)])
        n = h * 4 // 3; side = (w - n) // 2
        want = [('flush',)] * (waiting > 0) + [('black', True, 0xff000000, side + n, 0, w, h), ('black', True, 0xff000000, 0, 0, side, h)][::-1] + [('copy', side, 0, n, h, 512, 256, 0x1234567)]
        check('%dx%d movie, patched: waiting pictures first (%d), %d wide, black %d' % (w, h, waiting, n, side), ok2 and p == want)
for w, h in ((640, 480), (1600, 1200), (1280, 1024)):
    p, ok = movie(P, 0, 0, w, h, 0); check('%dx%d movie: left alone' % (w, h), ok and p == [('copy', 0, 0, w, h, 512, 256, 0x1234567)])
p, ok = movie(P, 100, 50, 1000, 300, 0); check('smaller movie: narrowed inside its own place', ok and p == [('black', True, 0xff000000, 100, 50, 400, 350), ('black', True, 0xff000000, 800, 50, 1100, 350), ('copy', 400, 50, 400, 300, 512, 256, 0x1234567)])
print('%d checks, %d failed' % (count, fail)); sys.exit(1 if fail else 0)
