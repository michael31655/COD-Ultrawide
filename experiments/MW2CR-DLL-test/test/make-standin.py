"""Usage: make-standin.py code.bin entry import_start import_end out.exe
Builds a SYNTHETIC stand-in for the campaign EXE. Nothing in it comes from the game: sizes, version,
data and "encrypted" code are made up. Only the kind of layout is the same: readable .rdata that
holds 64:27 once and 16:9 twice, and an encrypted .text. profile.py reads it like a real EXE."""
import random, struct, sys

code, entry, start, end, out = sys.argv[1:6]
BASE, STAMP, FIRST = 0x140000000, 0x53594E54, 0x400  # the stamp spells SYNT
TEXT, RDATA, DATA, CODE = 0x1000, 0x201000, 0x321000, 0x1321000
text = random.Random(1).randbytes(0x200000)
rdata = bytearray((b'made up read-only data, readable on disk. ' * 0x7000)[:0x120000])
for at, values in {0x51230: (0x4017B426,), 0x11990: (0x3CE38E39, 0x3FE38E39),  # 64:27, then 1/36 and 16:9
                   0x9FFF8: (0x3FE58469, 0x3FE38E39, 0x3FE1FC78),              # 16:9 inside a table
                   0x2597C: (0x40638E39,), 0x267EC: (0x3FAAAAAB,)}.items():    # 32:9 and 4:3
    struct.pack_into(f'<{len(values)}I', rdata, at, *values)
stored = bytes(0x8000)
with open(code, 'rb') as f:
    blob = f.read()
blob += bytes(-len(blob) % 512)
reloc = CODE + len(blob)
# An empty relocation block at the end lets Windows load the stand-in at a random address.
blob += struct.pack('<IIHH', 0x1000, 12, 0, 0) + bytes(500)
sections, at = [], FIRST
for name, size, address, raw, flags in ((b'.text', len(text), TEXT, text, 0x60000020), (b'.rdata', len(rdata), RDATA, rdata, 0x40000040),
                                        (b'.data', CODE - DATA, DATA, stored, 0xC0000040), (b'.test', len(blob), CODE, blob, 0xE0000060)):
    sections.append((name, size, address, len(raw), at, flags))
    at += len(raw)
h = bytearray(FIRST)
h[:2] = b'MZ'
struct.pack_into('<I', h, 60, 64)
h[64:68] = b'PE\0\0'
struct.pack_into('<HHIIIHH', h, 68, 0x8664, len(sections), STAMP, 0, 0, 240, 0x22)
o = 88
struct.pack_into('<HBBIIIII', h, o, 0x20B, 14, 0, len(blob), 0, 0, int(entry, 0) - BASE, 0x1000)
image = CODE + (len(blob) + 0xFFF & ~0xFFF)
struct.pack_into('<QIIHHHHHHIIIIHHQQQQII', h, o + 24, BASE, 0x1000, 512, 6, 0, 0, 0, 6, 0, 0, image, FIRST, 0, 3, 0x8160,
                 0x100000, 0x10000, 0x100000, 0x1000, 0, 16)
struct.pack_into('<II', h, o + 112 + 8, int(start, 0) - BASE, int(end, 0) - int(start, 0))
struct.pack_into('<II', h, o + 112 + 40, reloc, 12)
for i, (n, vs, va, rs, rp, ch) in enumerate(sections):
    struct.pack_into('<8sIIIIIIHHI', h, o + 240 + 40 * i, n, vs, va, rs, rp, 0, 0, 0, 0, ch)
with open(out, 'wb') as f:
    f.write(bytes(h) + text + rdata + stored + blob)
