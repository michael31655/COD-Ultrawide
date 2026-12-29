import hashlib, os, struct, sys
folder = sys.argv[1]
for name in ('cgamex86', 'uix86'):
    data = open(os.path.join(folder, name + '.patch'), 'rb').read()
    stock = open(os.path.join(folder, name + '.dll.bak'), 'rb').read()
    assert hashlib.sha256(stock).digest() == data[4:36]
    source, target, size, length, tail, changes, place = struct.unpack_from('<7I', data, 68)
    out = bytearray(stock) + data[-tail:]
    out[target:target + size] = stock[source:source + size]
    at = 96
    for _ in range(changes):
        offset, count = struct.unpack_from('<2I', data, at)
        out[offset:offset + count] = data[at + 8:at + 8 + count]
        at += 8 + count
    assert hashlib.sha256(out).digest() == data[36:68]
    if place != 0xffffffff:
        struct.pack_into('<2I', out, place, 5120, 1440)
    open(os.path.join(folder, name + '.dll'), 'wb').write(out)
