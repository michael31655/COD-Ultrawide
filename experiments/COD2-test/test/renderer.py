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
check('moved back by pefile, only the two numbers differ (%d bytes)' % len(diff), len(a) == len(b) and diff and all(0x116F4 <= i < 0x116F8 or 0x19BF90 <= i < 0x19BF98 for i in diff))
check('no relocation touches them', not any(r in fixups for s, n in ((0x116F4, 4), (0x19BF90, 8)) for r in range(s - 3, s + n)))
check('file offset equals address for both', pe.get_offset_from_rva(0x116F4) == 0x116F4 and pe.get_offset_from_rva(0x19BF90) == 0x19BF90)

S, P, R = Renderer(stock), Renderer(patched), rw / rh
for w, h in ((640, 480), (1920, 1080), (3440, 1440), (5120, 1440)):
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
print('%d checks, %d failed' % (count, fail)); sys.exit(1 if fail else 0)
