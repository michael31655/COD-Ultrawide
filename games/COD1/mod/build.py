# Builds the patch data for the installer from hook.c, text.c and the player's own stock DLLs.
#   python build.py <folder with stock cgamex86.dll and uix86.dll> <output folder>
# Writes cgamex86.patch and uix86.patch (offsets + new bytes only, no game bytes) and patched copies for testing.
import hashlib, os, struct, subprocess, sys, tempfile
HERE = os.path.dirname(os.path.abspath(__file__)); GCC = r'C:\msys64\mingw64\bin'
FILES = {
 'cgamex86.dll': dict(sha='6e51c61f3780654cbaecdef149810ccf3ab665aaeafa5ae75a13f714abc0f29b', header='cg.h', more=('image.c', 'msg.c', 'cross.c', 'shot.c'),
  extern=dict(cg_xscale=0x300fe9a0, cg_white=0x301016d0, cg_crosshair=0x3000ff00, cg_ownerdraw=0x3001e030, cg_weapon=0x30125668, cg_weapons=0x300ceb8c, cg_entities=0x3012adc0, cg_mounted=0x3011e414, game_scope=0x3000f770),
  # kind, address of the 4 bytes, value there now, our symbol
  edits=[('abs', 0x30022545, 0x300657e8, 'g_sys'),       # dllEntry stores the engine pointer here instead
         ('data', 0x300657e8, 0xffffffff, 'hook_sys'),   # and every request goes through hook_sys
         ('rel', 0x300119f4, 0x3000ff00, 'crosshair'), ('rel', 0x3001001f, 0x3000f770, 'cross_scope'), ('rel', 0x300128b5, 0x30022dd0, 'tile_pic'),
         ('abs', 0x3001ac5d, 0x3001e030, 'owner_draw')]),
 'uix86.dll': dict(sha='dd0738043c287a923357afe53bf2084fda8dd121ece20fcd57828bf5d8c68a4e', header='ui.h', more=('image.c', 'uilog.c', 'window.c', 'movie.c'),
  extern=dict(h_GetModuleHandleA=0x4002a040, h_GetProcAddress=0x4002a03c, h_float_list=0x40016790, h_white_image=0x401de76c, h_other_image=0x401de6ac, h_full_screen=0x4000cb00, h_set_menu=0x400079f7),
  edits=[('abs', 0x40017e85, 0x40034030, 'g_sys'), ('data', 0x40034030, 0xffffffff, 'hook_sys'),
         ('abs', 0x400347b8, 0x40016790, 'float_list'),
         ('abs', 0x40007a68, 0x400079f2, 'full_screen'), ('abs', 0x40007a6c, 0x400079f7, 'set_menu')]),
}
def run(*a):
    env = dict(os.environ, PATH=GCC + os.pathsep + os.environ['PATH'])
    env = dict(os.environ, PATH=GCC + os.pathsep + os.environ['PATH'])
    r = subprocess.run([os.path.join(GCC, a[0] + '.exe'), *a[1:]], env=env, capture_output=True, text=True)
    if r.returncode: sys.exit(r.stderr)
    return r.stdout
def align(v, a): return (v + a - 1) & ~(a - 1)

def link(tmp, objs, extern, base):
    """Flat code image, flat data image and symbol table with the code at base."""
    ld = os.path.join(tmp, 'x.ld')
    open(ld, 'w').write('OUTPUT_FORMAT(pei-i386)\nSECTIONS { . = 0x%x; __image_base__ = 0; .text : { *(.text*) *(.rdata*) *(.rodata*) }\n'
        '. = ALIGN(0x1000); .data : { *(.data*) *(.bss*) *(COMMON) LONG(0) } /DISCARD/ : { *(*) } }' % base)
    exe = os.path.join(tmp, 'x.exe')
    run('ld', '-m', 'i386pe', '-T', ld, '--image-base', '0', '--no-insert-timestamp', '-e', '0', '-o', exe,
        *['--defsym=_%s=0x%x' % kv for kv in extern.items()], *objs)
    out = []
    for s in ('.text', '.data'):
        f = os.path.join(tmp, 'x' + s); run('objcopy', '-O', 'binary', '--set-section-flags', '.data=alloc,load,contents', '-j', s, exe, f)
        out.append(open(f, 'rb').read())
    sym = {l.split()[2][1:]: int(l.split()[0], 16) for l in run('nm', exe).splitlines() if len(l.split()) == 3 and l.split()[2][0] == '_'}
    return out[0], out[1], sym

def build(name, stock, out):
    c = FILES[name]; d = bytearray(open(stock, 'rb').read())
    assert hashlib.sha256(d).hexdigest() == c['sha'], name + ' is not the stock file'
    pe, = struct.unpack_from('<I', d, 60); nsec, = struct.unpack_from('<H', d, pe + 6)
    opt = pe + 24; st = opt + struct.unpack_from('<H', d, pe + 20)[0]; ib, = struct.unpack_from('<I', d, opt + 28)
    secs = [struct.unpack_from('<4I', d, st + 40 * i + 8) for i in range(nsec)]   # vsize, rva, rawsize, raw
    def off(va):
        for vs, rva, rs, rp in secs:
            if rva <= va - ib < rva + rs: return va - ib - rva + rp
    top = align(max(s[1] + s[0] for s in secs), 0x1000); assert len(d) == max(s[2] + s[3] for s in secs)
    with tempfile.TemporaryDirectory() as tmp:
        objs = []
        for src in ('hook.c', 'text.c') + c.get('more', ()):
            o = os.path.join(tmp, src + '.o'); objs.append(o)
            run('gcc', '-m32', '-march=pentium4', '-mfpmath=sse', '-Os', '-fno-tree-vectorize', '-mstackrealign', '-fno-strict-aliasing', '-ffreestanding',
                '-fno-builtin', '-fno-asynchronous-unwind-tables', '-fno-ident', '-fno-common', '-Wall', '-Wextra', '-Werror',
                '-include', os.path.join(HERE, c['header']), '-c', os.path.join(HERE, src), '-o', o)
        D = 0x100000   # link a second time one megabyte higher: the words that differ are the ones needing relocation
        code, data, sym = link(tmp, objs, c['extern'], ib + top)
        code2, data2, _ = link(tmp, objs, {k: v + D for k, v in c['extern'].items()}, ib + top + D)
    data_rva = align(top + len(code), 0x1000); fix = []
    for blob, blob2, rva in ((code, code2, top), (data, data2, data_rva)):
        assert len(blob) == len(blob2); k = 0
        while k < len(blob) - 3:
            if blob[k:k + 4] != blob2[k:k + 4] and (struct.unpack_from('<I', blob2, k)[0] - struct.unpack_from('<I', blob, k)[0]) & 0xffffffff == D:
                fix.append(rva + k); k += 4
            else: assert blob[k] == blob2[k], 'odd difference'; k += 1
    # The existing relocation table, then ours.
    rdir = opt + 96 + 40; rrva, rsize = struct.unpack_from('<II', d, rdir); old = bytes(d[off(ib + rrva):off(ib + rrva) + rsize])
    known = set(); p = 0
    while p < rsize:
        page, size = struct.unpack_from('<II', old, p)
        for q in range(p + 8, p + size, 2):
            e, = struct.unpack_from('<H', old, q)
            if e >> 12 == 3: known.add(page + (e & 0xfff))
        p += size
    assert p == rsize
    changes = {}
    for kind, va, now, symbol in c['edits']:
        o = off(va); cur, = struct.unpack_from('<I', d, o); new = sym[symbol]
        if kind == 'rel':
            assert d[o - 1] == 0xe8 and (va + 4 + cur) & 0xffffffff == now and va - ib not in known; new = (new - va - 4) & 0xffffffff
        else:
            assert cur == now, hex(va); assert (va - ib in known) == (kind == 'abs'), hex(va)
            if kind == 'data': fix.append(va - ib)
        changes[o] = struct.pack('<I', new)
    new = b''
    for page in sorted({r & ~0xfff for r in fix}):
        e = [0x3000 | (r & 0xfff) for r in sorted(fix) if r & ~0xfff == page]; e += [0] * (len(e) & 1)
        new += struct.pack('<II', page, 8 + 2 * len(e)) + struct.pack('<%dH' % len(e), *e)
    rel = old + new
    rel_rva = align(data_rva + len(data), 0x1000); tail = b''; heads = b''; raw = len(d)
    for nm, rva, blob, flags in ((b'.uwcode', top, code, 0x60000020), (b'.uwdata', data_rva, data, 0xc0000040), (b'.uwreloc', rel_rva, rel, 0x42000040)):
        body = blob + bytes(-len(blob) % 0x1000)
        heads += struct.pack('<8s6I2HI', nm, len(blob), rva, len(body), raw + len(tail), 0, 0, 0, 0, flags); tail += body
    assert not any(d[st + 40 * nsec:st + 40 * (nsec + 3)]) and st + 40 * (nsec + 3) <= secs[0][3]
    changes[st + 40 * nsec] = heads; changes[pe + 6] = struct.pack('<H', nsec + 3)
    changes[opt + 56] = struct.pack('<I', align(rel_rva + len(rel), 0x1000)); changes[rdir] = struct.pack('<II', rel_rva, len(rel))
    full = bytearray(d) 
    for o, b in changes.items(): full[o:o + len(b)] = b
    full += tail
    place = 0xffffffff if 'uw_preset' not in sym else sym['uw_preset'] - ib - data_rva + len(d) + align(len(code), 0x1000) + 16
    if place != 0xffffffff: assert full[place - 16:place] == b'COD-ULTRAWIDE-S\0' and not any(full[place:place + 12])
    # The installer copies the old relocation table from the stock file, so none of it is stored in the patch.
    at = len(tail) - align(len(rel), 0x1000); tail2 = bytearray(tail); tail2[at:at + rsize] = bytes(rsize)
    copy = (off(ib + rrva), len(d) + at, rsize)
    patch = struct.pack('<4s32s32s3IIIII', b'UWP2', hashlib.sha256(d).digest(), hashlib.sha256(full).digest(), *copy, len(d), len(tail2), len(changes), place)
    for o, b in sorted(changes.items()): patch += struct.pack('<II', o, len(b)) + b
    patch += tail2
    os.makedirs(out, exist_ok=True); base = name[:-4]
    open(os.path.join(out, base + '.patch'), 'wb').write(patch); open(os.path.join(out, base + '.patched.dll'), 'wb').write(full)
    open(os.path.join(out, base + '.sym'), 'w').write(''.join('%s %x\n' % kv for kv in sorted(sym.items())))
    print(name, 'code', len(code), 'data', len(data), 'new relocations', len(fix), 'patched', len(full), hashlib.sha256(full).hexdigest())

for n in FILES: build(n, os.path.join(sys.argv[1], n), sys.argv[2])
