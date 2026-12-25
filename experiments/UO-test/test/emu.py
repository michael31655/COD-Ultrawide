# Runs functions of the stock or patched game DLLs in an emulator, with a stand-in for the engine.
# Needs: pip install unicorn. No game program is started.
import struct
from unicorn import *
from unicorn.x86_const import *
def fi(v): return struct.unpack('<i', struct.pack('<f', v))[0] & 0xffffffff
def ff(v): return struct.unpack('<f', struct.pack('<I', v & 0xffffffff))[0]
STACK, STUB, HEAP = 0x100000, 0x50000000, 0x51000000
class DLL:
    def __init__(s, path, sym=None, base=None):
        d = open(path, 'rb').read(); pe, = struct.unpack_from('<I', d, 60); opt = pe + 24
        n, = struct.unpack_from('<H', d, pe + 6); st = opt + struct.unpack_from('<H', d, pe + 20)[0]
        s.pref, = struct.unpack_from('<I', d, opt + 28); size, = struct.unpack_from('<I', d, opt + 56); s.base = base or s.pref
        s.delta = s.base - s.pref; img = bytearray(size); img[:0x1000] = d[:0x1000]
        for k in range(n):
            vs, va, rs, rp = struct.unpack_from('<4I', d, st + 40 * k + 8); img[va:va + min(rs, max(vs, rs))] = d[rp:rp + rs]
        s.relocs = 0
        if s.delta:
            r, z = struct.unpack_from('<II', d, opt + 136); end = r + z
            while r < end:
                page, sz = struct.unpack_from('<II', img, r)
                for q in range(r + 8, r + sz, 2):
                    e, = struct.unpack_from('<H', img, q)
                    if e >> 12 == 3:
                        o = page + (e & 0xfff); struct.pack_into('<I', img, o, (struct.unpack_from('<I', img, o)[0] + s.delta) & 0xffffffff); s.relocs += 1
                r += sz
        s.mu = mu = Uc(UC_ARCH_X86, UC_MODE_32); mu.mem_map(s.base, (size + 0xffff) & ~0xffff); mu.mem_write(s.base, bytes(img))
        mu.mem_map(STACK, 0x100000); mu.mem_map(STUB, 0x1000); mu.mem_map(HEAP, 0x100000); mu.mem_write(STUB, b'\xc3' * 0x1000)
        s.sym = {l.split()[1]: int(l.split()[0], 16) + s.delta for l in open(sym)} if sym else {}
        # exports
        s.exp = {}; x, = struct.unpack_from('<I', img, opt + 96)
        nn, = struct.unpack_from('<I', img, x + 24); fa, na, oa = struct.unpack_from('<3I', img, x + 28)
        for k in range(nn):
            p, = struct.unpack_from('<I', img, na + 4 * k); nm = bytes(img[p:img.index(0, p)]).decode()
            s.exp[nm] = s.base + struct.unpack_from('<I', img, fa + 4 * struct.unpack_from('<H', img, oa + 2 * k)[0])[0]
        s.log = []; s.handler = None; mu.hook_add(UC_HOOK_CODE, s._sys, begin=STUB, end=STUB)
        s.heap = HEAP; s.fpu = 0; s.win = {}; s.next = STUB + 0x200
    def _sys(s, mu, a, sz, ud):
        sp = mu.reg_read(UC_X86_REG_ESP); args = struct.unpack('<16I', bytes(mu.mem_read(sp + 4, 64)))
        r = s.handler(args) if s.handler else 0
        mu.reg_write(UC_X86_REG_EAX, (r or 0) & 0xffffffff)
        # An engine function may destroy these.
        mu.reg_write(UC_X86_REG_ECX, 0xdeadbeef); mu.reg_write(UC_X86_REG_EDX, 0xdeadbeef)
    def a(s, va): return va + s.delta
    def w32(s, va, *v): s.mu.mem_write(va, struct.pack('<%dI' % len(v), *[x & 0xffffffff for x in v]))
    def r32(s, va, n=1): return struct.unpack('<%dI' % n, bytes(s.mu.mem_read(va, 4 * n)))
    def wf(s, va, *v): s.mu.mem_write(va, struct.pack('<%df' % len(v), *v))
    def rf(s, va, n=1): return struct.unpack('<%df' % n, bytes(s.mu.mem_read(va, 4 * n)))
    def alloc(s, b): p = s.heap; s.mu.mem_write(p, b); s.heap += (len(b) + 31) & ~15; return p
    def call(s, va, *args, **regs):
        mu = s.mu; sp = STACK + 0xf0000 - 4 * len(args)
        s.w32(sp, *[fi(x) if isinstance(x, float) else x for x in args]); s.w32(sp - 4, STUB + 0x100); mu.reg_write(UC_X86_REG_ESP, sp - 4)
        keep = dict(ebx=0x11111111, esi=0x22222222, edi=0x33333333, ebp=0x44444444); keep.update(regs)
        for k, v in keep.items(): mu.reg_write(globals()['UC_X86_REG_' + k.upper()], fi(v) if isinstance(v, float) else v)
        mu.reg_write(UC_X86_REG_FPCW, 0x37f); mu.reg_write(UC_X86_REG_FPTAG, 0xffff); mu.reg_write(UC_X86_REG_FPSW, 0)
        try: mu.emu_start(va, STUB + 0x100, count=5000000)
        except UcError as e: raise RuntimeError('%s at %x' % (e, mu.reg_read(UC_X86_REG_EIP) - s.delta)) from None
        assert mu.reg_read(UC_X86_REG_EIP) == STUB + 0x100, 'did not return: ' + hex(mu.reg_read(UC_X86_REG_EIP))
        assert mu.reg_read(UC_X86_REG_ESP) == sp, 'stack not balanced'
        assert (mu.reg_read(UC_X86_REG_FPSW) >> 11) & 7 == s.fpu, 'floating point stack not balanced'
        for k in ('ebx', 'esi', 'edi', 'ebp'):
            assert mu.reg_read(globals()['UC_X86_REG_' + k.upper()]) == (fi(keep[k]) if isinstance(keep[k], float) else keep[k]), k + ' not preserved'
        return mu.reg_read(UC_X86_REG_EAX)
    def windows(s, module_slot, proc_slot, functions=None):
        """functions: name -> (number of arguments, python function or machine code). None: Windows offers nothing."""
        def add(n, f):
            p = s.next; s.next += 0x20; s.mu.mem_write(p, f if isinstance(f, bytes) else b'\xc2' + struct.pack('<H', 4 * n)); s.win[p] = (n, f); return p
        def hook(mu, a, sz, ud):
            if a not in s.win or isinstance(s.win[a][1], bytes): return
            n, f = s.win[a]; args = struct.unpack('<%dI' % n, bytes(mu.mem_read(mu.reg_read(UC_X86_REG_ESP) + 4, 4 * n))) if n else ()
            mu.reg_write(UC_X86_REG_EAX, (f(*args) or 0) & 0xffffffff); mu.reg_write(UC_X86_REG_ECX, 0xdeadbeef); mu.reg_write(UC_X86_REG_EDX, 0xdeadbeef)
        s.mu.hook_add(UC_HOOK_CODE, hook, begin=STUB + 0x200, end=STUB + 0xfff)
        text = lambda p: bytes(s.mu.mem_read(p, 64)).split(b'\0')[0].decode()
        known = {k: add(*v) for k, v in (functions or {}).items()}
        s.w32(s.a(module_slot), add(1, lambda m: 0x7000 if functions else 0)); s.w32(s.a(proc_slot), add(2, lambda m, n: known.get(text(n), 0)))
