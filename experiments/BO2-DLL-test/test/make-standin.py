"""Usage: make-standin.py stock.exe code.bin entry import_va import_size out.exe [stamp|ratio]
Builds the stand-in: the game's sections at their real addresses, but the test program's code,
entry point and import table. The game's code stays as stored, encrypted, and is never run.
The last argument makes a variant that the DLL must leave alone."""
import struct, sys
stock, code, entry, imp, impsize, out = sys.argv[1:7]
variant = sys.argv[7] if len(sys.argv) > 7 else ''
d = bytearray(open(stock, 'rb').read()); blob = open(code, 'rb').read()
pe = struct.unpack_from('<I', d, 60)[0]; n = struct.unpack_from('<H', d, pe + 6)[0]
table = pe + 24 + struct.unpack_from('<H', d, pe + 20)[0]
head = {bytes(d[table + 40 * i:table + 40 * i + 8]).rstrip(b'\0').decode(): table + 40 * i for i in range(n)}
rsrc = head['.rsrc']
size, rva, rawsize, raw = struct.unpack_from('<4I', d, rsrc + 8)
assert rva == 0x3CE1000 and len(blob) < rawsize
d[raw:raw + rawsize] = bytes(rawsize); d[raw:raw + len(blob)] = blob
struct.pack_into('<I', d, rsrc + 8, rawsize); struct.pack_into('<I', d, rsrc + 36, 0xE0000020)
struct.pack_into('<I', d, head['.text'] + 36, 0xE0000020)   # the test plays Steam's part and replaces code bytes
d[rsrc:rsrc + 8] = b'.test\0\0\0'
bind = struct.unpack_from('<4I', d, head['.bind'] + 8)
d[bind[3]:bind[3] + bind[2]] = bytes(bind[2])               # Steam's startup code is not included
d = d[:bind[3] + (bind[2] + 511 & ~511)] ; d += bytes(bind[3] + (bind[2] + 511 & ~511) - len(d))
for i in range(16): struct.pack_into('<II', d, pe + 120 + 8 * i, 0, 0)
struct.pack_into('<II', d, pe + 128, int(imp, 0) - 0x400000, int(impsize, 0))
struct.pack_into('<I', d, pe + 40, int(entry, 0) - 0x400000)
struct.pack_into('<H', d, pe + 92, 3)       # console, so no window of its own
struct.pack_into('<I', d, pe + 88, 0)
if variant == 'stamp': struct.pack_into('<I', d, pe + 8, 0x12345678)
if variant == 'ratio': struct.pack_into('<f', d, 0x724C60, 3440 / 1440)
open(out, 'wb').write(d)
