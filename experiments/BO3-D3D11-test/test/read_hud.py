# Reads a .hud file: what each HUD step was drawn with. Kinds: 1 vertices, 2 per-instance data, 3 indices, 4 vertex constants, 5 vertex shader resource.
import struct, sys
NAMES = {1: 'vertices', 2: 'instances', 3: 'indices', 4: 'constants', 5: 'resource'}
def parts(path):
    b = open(path, 'rb').read(); p = 0
    while p < len(b):
        magic, step, kind, slot, size, stride, _ = struct.unpack_from('<7I', b, p); assert magic == 0x54524150
        yield step, kind, slot, stride, b[p + 28:p + 28 + size]; p += 28 + size
if __name__ == '__main__':
    n = {}
    for step, kind, slot, stride, data in parts(sys.argv[1]): n[NAMES[kind]] = n.get(NAMES[kind], 0) + 1; last = (step, kind, struct.unpack_from('<4f', data)) if kind == 4 else None
    print('HUD details:', n, last)
