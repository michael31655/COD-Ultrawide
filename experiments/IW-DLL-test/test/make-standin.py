"""Usage: make-standin.py stock.exe code.bin entry import_start import_end out.exe [stamp]
Builds the stand-in: a program with the game's version, size and memory layout. Only the stored
read-only data is copied, because the DLL compares it. The game's code is left out.
'stamp' makes a different version that the DLL must leave alone."""
import struct, sys
stock, code, entry, start, end, out = sys.argv[1:7]
BASE = 0x140000000
with open(stock, 'rb') as f:
    f.seek(0x1433800); rdata = f.read(0x30C000)
blob = open(code, 'rb').read(); blob += bytes(-len(blob) % 512)
first = 0x400
sections = [(b'.text', 0x1434000, 0x1000, 0, 0, 0xC0000080), (b'.rdata', 0x30C000, 0x1435000, len(rdata), first, 0x40000040),
            (b'.data', 0x9B73000, 0x1741000, 0, 0, 0xC0000080), (b'.test', 0x104D400, 0xB2B4000, len(blob), first + len(rdata), 0xE0000060)]
h = bytearray(first); h[:2] = b'MZ'; struct.pack_into('<I', h, 60, 64); h[64:68] = b'PE\0\0'
stamp = 0x12345678 if 'stamp' in sys.argv[7:] else 0x5AD6A265
struct.pack_into('<HHIIIHH', h, 68, 0x8664, len(sections), stamp, 0, 0, 240, 0x22)
o = 88
struct.pack_into('<HBBIIIII', h, o, 0x20B, 14, 0, len(blob), 0, 0, int(entry, 0) - BASE, 0x1000)
struct.pack_into('<QIIHHHHHHIIIIHHQQQQII', h, o + 24, BASE, 0x1000, 512, 6, 0, 0, 0, 6, 0, 0, 0xC301400, first, 0, 3, 0x8120,
                 0x100000, 0x10000, 0x100000, 0x1000, 0, 16)
struct.pack_into('<II', h, o + 112 + 8, int(start, 0) - BASE, int(end, 0) - int(start, 0))
for i, (n, vs, va, rs, rp, ch) in enumerate(sections):
    struct.pack_into('<8sIIIIIIHHI', h, o + 240 + 40 * i, n, vs, va, rs, rp, 0, 0, 0, 0, ch)
open(out, 'wb').write(bytes(h) + rdata + blob)
