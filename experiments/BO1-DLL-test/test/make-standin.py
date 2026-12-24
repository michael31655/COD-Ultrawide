"""Usage: make-standin.py stock.exe code.bin entry import_va import_size out.exe [stamp|ratio]
Builds the stand-in: the game's sections at their real addresses, but the test program's code,
entry point and import table. The last argument makes a variant that the DLL must leave alone."""
import struct, sys
stock, code, entry, imp, impsize, out = sys.argv[1:7]
variant = sys.argv[7] if len(sys.argv) > 7 else ''
d = bytearray(open(stock, 'rb').read()); blob = open(code, 'rb').read()
pe = struct.unpack_from('<I', d, 60)[0]; n = struct.unpack_from('<H', d, pe + 6)[0]
table = pe + 24 + struct.unpack_from('<H', d, pe + 20)[0]
rsrc = next(table + 40 * i for i in range(n) if d[table + 40 * i:table + 40 * i + 5] == b'.rsrc')
size, rva, rawsize, raw = struct.unpack_from('<4I', d, rsrc + 8)
assert rva == 0x4263000 and len(blob) < 0x13000 <= rawsize - 32
d = d[:raw + rawsize]                       # drop the signature
d[raw:raw + rawsize] = bytes(rawsize); d[raw:raw + len(blob)] = blob
struct.pack_into('<I', d, rsrc + 8, rawsize); struct.pack_into('<I', d, rsrc + 36, 0xE0000020)
d[rsrc:rsrc + 8] = b'.test\0\0\0'
for i in range(16): struct.pack_into('<II', d, pe + 120 + 8 * i, 0, 0)
struct.pack_into('<II', d, pe + 128, int(imp, 0) - 0x400000, int(impsize, 0))
struct.pack_into('<I', d, pe + 40, int(entry, 0) - 0x400000)
struct.pack_into('<H', d, pe + 92, 3)       # console, so no window can appear
struct.pack_into('<I', d, pe + 88, 0)
if variant == 'stamp': struct.pack_into('<I', d, pe + 8, 0x12345678)
if variant == 'ratio': struct.pack_into('<f', d, 0x7603CC, 3440 / 1440)
def total(a, b):
    h = 2166136261
    for v in struct.unpack('<%dI' % ((b - a) // 4), d[a:b]): h = (h ^ v) * 16777619 & 0xFFFFFFFF
    return h
f = lambda va: va - 0x9A3000 + 0x5A2000
struct.pack_into('<4I', d, raw + 0x13000, struct.unpack_from('<I', d, 0x7603CC)[0],
    total(f(0x9A3000), f(0xB613CC)), total(f(0xB613D0), f(0xB6B800)), total(0x76A800, 0x76A800 + 0x3A400))
open(out, 'wb').write(d)
