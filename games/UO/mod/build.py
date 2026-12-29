"""Builds the two patches from the C files here. Usage: build.py <folder with the stock DLLs> <gcc bin folder> <work folder>
Writes uo_cgamex86.patch and uo_uix86.patch here. A patch holds only this project's own code and the
changed bytes, never a copy of the game file."""
import hashlib, os, struct, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
FILES = {
    'uo_cgamex86.dll': dict(
        define='CG', sources=('hook', 'text', 'image', 'msg', 'cross', 'shot'), size=520192, sha='38F65A0DFB63B69B2029524C8A7445256BF6281BD338213C4CEDFF17B30E4E9B',
        entry=0x30029EE0, sysptr=0x3006E980,
        symbols=dict(h_scale_x=0x3024B740, h_white=0x3024E4B0, h_weapon=0x30275DF0, h_weapons=0x3013D478, h_entities=0x3027B740, h_mounted=0x3026DF88, game_scope=0x300110B0, h_view=0x30275EB0, h_crosshair=0x300117D0,
                     h_weapon_select=0x300339A0, h_objectives=0x30026FF0, h_owner_draw=0x30025690),
        calls={0x30011942: ('game_scope', 'cross_scope'), 0x30013363: ('h_crosshair', 'w_crosshair'), 0x3001338C: ('h_weapon_select', 'w_weapon_select'),
               0x300133A5: ('h_objectives', 'w_objectives')},
        # A stored absolute address: same place, new target. Its relocation still applies.
        pointers={0x30022152: ('h_owner_draw', 'w_owner_draw')}),
    'uo_uix86.dll': dict(
        define='UI', sources=('hook', 'text', 'image', 'uilog', 'window', 'movie'), size=258048, sha='DD1C36329C30A89BAEA4C119A8F19F0D58D52FDC81BC45DF2B429D5530959513',
        entry=0x40018560, sysptr=0x4003AA58, calls={},
        symbols=dict(h_float_list=0x40016DE0, h_GetModuleHandleA=0x4002B058, h_GetProcAddress=0x4002B054, h_white_image=0x4020508C, h_other_image=0x40204FCC, h_full_screen=0x4000CF80, h_full_case=0x40007CF6, h_set_menu=0x40007CFB),
        pointers={0x4003A828: ('h_float_list', 'float_list'), 0x40007D6C: ('h_full_case', 'full_screen'), 0x40007D70: ('h_set_menu', 'set_menu')}),  # the menu keyword table
}
u16 = lambda b, a: struct.unpack_from('<H', b, a)[0]
u32 = lambda b, a: struct.unpack_from('<I', b, a)[0]
pad = lambda b, n=0x1000: bytes(b) + bytes(-len(b) % n)


def link(gcc, work, name, info, code, moved):
    """The payload at address code, with the game's own addresses shifted by the same amount."""
    def run(tool, *a):
        r = subprocess.run([f'{gcc}/{tool}.exe', *a], capture_output=True, text=True, env=dict(os.environ, PATH=gcc + ';' + os.environ['PATH']))
        if r.returncode: sys.exit(r.stderr)
        return r.stdout
    objs = []
    for source in info['sources']:
        obj = f'{work}/{name}-{source}.o'
        run('gcc', '-m32', '-march=i686', '-mfpmath=387', '-Os', '-ffreestanding', '-fno-ident', '-fno-asynchronous-unwind-tables', '-fno-common',
            '-fno-stack-protector', '-fno-strict-aliasing', '-mpreferred-stack-boundary=2', '-fno-tree-loop-distribute-patterns', '-Wall', '-Wextra', '-Werror',
            '-D' + info['define'], '-c', f'{HERE}/{source}.c', '-o', obj)
        objs.append(obj)
    script, exe = f'{work}/{name}.ld', f'{work}/{name}.exe'
    with open(script, 'w') as f:
        f.write('SECTIONS {\n . = 0x%X; __image_base__ = 0;\n .text : { *(.text*) *(.rdata*) *(.rodata*) }\n . = ALIGN(0x1000);\n'
                ' .data : { *(.data*) *(.bss*) LONG(0) }\n /DISCARD/ : { *(*) }\n}\n' % code)
    defs = [f'--defsym=_{k}=0x{v + moved:X}' for k, v in dict(info['symbols'], h_sysptr=info['sysptr']).items()]
    run('ld', '-m', 'i386pe', '-T', script, '--image-base', '0', '--no-insert-timestamp', '-e', '0', *defs, *objs, '-o', exe)
    out = []
    for section in '.text', '.data':
        run('objcopy', '-O', 'binary', '--set-section-flags', '.data=alloc,load,contents', '-j', section, exe, f'{work}/{name}{section}')
        raw = open(f'{work}/{name}{section}', 'rb').read()
        assert len(raw) % 0x1000 <= 0xFF0  # the installer keeps the preset number in the last 4 bytes
        out.append(pad(raw))
    rows = [r.split() for r in run('nm', exe).splitlines()]
    return {r[2][1:]: int(r[0], 16) for r in rows if len(r) == 3 and r[2][0] == '_'}, out[0], out[1]


def relocations(b, pe):
    rva, size = struct.unpack_from('<2I', b, pe + 24 + 96 + 40)
    heads = [struct.unpack_from('<4I', b, pe + 24 + u16(b, pe + 20) + 40 * i + 8) for i in range(u16(b, pe + 6))]
    o = next(p for s, v, r, p in heads if v == rva)
    end, slots = o + size, []
    while o < end:
        page, n = struct.unpack_from('<2I', b, o)
        assert n >= 8
        for i in range(8, n, 2):
            e = u16(b, o + i)
            assert e >> 12 in (0, 3)
            if e >> 12: slots.append(page + (e & 0xFFF))
        o += n
    assert o == end
    return slots


def patch(folder, gcc, work, file, info):
    old = open(os.path.join(folder, file), 'rb').read()
    assert len(old) == info['size'] and hashlib.sha256(old).hexdigest().upper() == info['sha'], file + ' is not the stock file'
    new = bytearray(old)
    pe = u32(old, 60)
    count, table = u16(old, pe + 6), pe + 24 + u16(old, pe + 20)
    base, image = u32(old, pe + 52), u32(old, pe + 80)
    old_slots = relocations(old, pe)
    symbols, text, data = link(gcc, work, file[:-4], info, base + image, 0)
    _, text2, data2 = link(gcc, work, file[:-4], info, base + image + 0x100000, 0x100000)
    # Two builds one megabyte apart differ only where an absolute address is stored.
    a, b, slots, i = text + data, text2 + data2, [], 0
    assert len(text) == len(text2) and len(a) == len(b)
    while i < len(a):
        if a[i] == b[i]:
            i += 1
            continue
        assert u32(b, i - 2) - u32(a, i - 2) == 0x100000, hex(i)  # its third byte is the first to change
        slots.append(image + i - 2)
        i += 2

    # .text, .rdata and .data have the same file offset and relative address in both files.
    for va, (before, after) in info['pointers'].items():
        assert u32(old, va - base) == info['symbols'][before] and va - base in old_slots, hex(va)
        struct.pack_into('<I', new, va - base, symbols[after])
    for va, (before, after) in info['calls'].items():
        o = va - base
        assert old[o] == 0xE8 and va + 5 + struct.unpack_from('<i', old, o + 1)[0] == info['symbols'][before], hex(va)
        assert not any(o - 3 <= s <= o + 4 for s in old_slots)
        struct.pack_into('<i', new, o + 1, symbols[after] - va - 5)
    # dllEntry only stored the engine's pointer. Its relocated operand ends up behind the jump, where nothing runs.
    o = info['entry'] - base
    assert old[o:o + 10] == bytes.fromhex('8B442404A3') + struct.pack('<I', info['sysptr']) + b'\xC3' and o + 5 in old_slots
    new[o:o + 5] = b'\xE9' + struct.pack('<i', symbols['w_entry'] - info['entry'] - 5)

    # New relocations go behind the existing ones, in the unused rest of that section.
    rva, size = struct.unpack_from('<2I', old, pe + 24 + 96 + 40)
    blocks = b''
    for page in sorted({s & ~0xFFF for s in slots}):
        entries = [0x3000 | s & 0xFFF for s in slots if s & ~0xFFF == page]
        entries += [0] * (len(entries) & 1)
        blocks += struct.pack('<2I', page, 8 + 2 * len(entries)) + struct.pack('<%dH' % len(entries), *entries)
    for i in range(count):
        length, va, raw, at = struct.unpack_from('<4I', old, table + 40 * i + 8)
        if va == rva:
            assert size + len(blocks) <= min(length, raw) and not any(old[at + size:at + raw])
            new[at + size:at + size + len(blocks)] = blocks
    struct.pack_into('<I', new, pe + 24 + 96 + 44, size + len(blocks))
    # Two sections at the end: code, then data.
    at, o = len(old), table + 40 * count
    assert at % 0x1000 == 0 and not any(old[o:o + 80]) and u32(old, pe + 84) >= o + 80
    struct.pack_into('<8s6I2HI', new, o, b'.uwcode', len(text), image, len(text), at, 0, 0, 0, 0, 0x60000020)
    struct.pack_into('<8s6I2HI', new, o + 40, b'.uwdata', len(data), image + len(text), len(data), at + len(text), 0, 0, 0, 0, 0xC0000040)
    struct.pack_into('<H', new, pe + 6, count + 2)
    struct.pack_into('<I', new, pe + 80, image + len(a))
    result = bytes(new) + a
    assert relocations(result, pe) == old_slots + slots

    edits, i = [], 0
    while i < len(old):
        j = i
        while j < len(old) and old[j] != new[j]: j += 1
        if j > i: edits.append((i, bytes(new[i:j])))
        i = j + 1
    # Where the installer puts the chosen size: right behind this mark, 12 bytes that are zero here.
    mark, spot = b'COD-ULTRAWIDE-S\0', 0
    if 'uw_preset' in symbols:
        spot = result.index(mark) + len(mark)
        assert result.count(mark) == 1 and not any(result[spot:spot + 12])
        assert spot - len(mark) - at == symbols['uw_preset'] - base - image  # .uwcode and .uwdata lie as in memory
    out = bytes.fromhex(info['sha']) + hashlib.sha256(result).digest() + struct.pack('<4I', len(old), len(edits), len(a), spot)
    for i, b in edits: out += struct.pack('<2I', i, len(b)) + b
    open(os.path.join(HERE, file[:-4] + '.patch'), 'wb').write(out + a)
    open(os.path.join(work, file), 'wb').write(result)
    open(os.path.join(work, file[:-4] + '.sym'), 'w').write('\n'.join('%X %s' % (v, k) for k, v in symbols.items()))
    print(f'{file}: {len(edits)} edits, {sum(len(b) for _, b in edits)} bytes changed, {len(a)} added, {len(slots)} new relocations, SHA-256 {hashlib.sha256(result).hexdigest().upper()}')


if __name__ == '__main__':
    folder, gcc, work = (p.replace('\\', '/') for p in sys.argv[1:4])
    os.makedirs(work, exist_ok=True)
    for file, info in FILES.items(): patch(folder, gcc, work, file, info)
