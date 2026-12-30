import os, shutil, struct, subprocess, sys, tempfile, zlib
game = sys.argv[1] if len(sys.argv) > 1 else 'R:/SteamLibrary/steamapps/common/Call of Duty 4'
mod = sys.argv[2] if len(sys.argv) > 2 else None
here = os.path.dirname(os.path.abspath(__file__))
def unpack(name): return zlib.decompressobj().decompress(open(game + '/zone/english/' + name + '.ff', 'rb').read()[12:])
common, ui = unpack('common'), unpack('ui')
def area(d, at): return struct.unpack_from('<4f2i', d, at)
def window(d, at): return area(d, at + 4), area(d, at + 28), struct.unpack_from('<2i', d, at + 0x38), struct.unpack_from('<4f', d, at + 0x58)
def wins(d):
    for mark in (880.0, 2000.0):
        key, at = struct.pack('<f', mark), 0
        while True:
            at = d.find(key, at + 1)
            if at < 0: break
            shown, own, look, fore = window(d, at - 12)
            if look == (3, 0) and own[2] == mark and shown[2] == mark and fore[:3] == (0, 0, 0): yield at - 12
tints = [bytes(d[w:w + 372]) for d in (common, ui) for w in wins(d)]
wanted = [t for t in tints if (struct.unpack_from('<f', t, 0x64)[0] == .75 and area(t, 28) == (-120, 0, 880, 480, 0, 0)) or abs(struct.unpack_from('<f', t, 0x64)[0] - .275) < 1e-6 and area(t, 28)[3] == 2000]
def menu(name):
    n = common.index(name.encode() + b'\0'); head = bytes(common[n - 0x11C:n]); count = struct.unpack_from('<i', head, 0xA4)[0]
    items, at = [], n
    while len(items) < count:
        at += 1
        s, o, look, _ = window(common, at)
        if s[:4] == o[:4] and s[4:] == (2, 2) and o[4:] in ((0, 0), (2, 2)) and all(v == int(v) and abs(v) < 1000 for v in s[:4]) and s[1] and struct.unpack_from('<f', common, at + 0x48)[0] == 1:
            items.append(bytes(common[at:at + 372])); at += 371
    return name, head, items
menus = [menu('weaponjavelinhud'), menu('facemaskoverlay')]

def zone(base, pad):
    out, places = bytearray(b'\x11' * pad), {}
    for name, head, items in menus:
        out += b'\0' * (-len(out) % 4)
        text = len(out); out += name.encode() + b'\0'; out += b'\0' * (-len(out) % 4)
        spots = []
        for i in items: spots.append(len(out)); out += i
        table = len(out); out += b''.join(struct.pack('<I', base + s) for s in spots)
        at = len(out); h = bytearray(head); struct.pack_into('<I', h, 0, base + text); struct.pack_into('<I', h, 0x118, base + table); out += h
        places[name] = at, spots
    places['tints'] = []
    for t in tints:
        places['tints'].append(len(out)); out += t; out += b'\x22' * 65476
    return bytes(out), places

def placed(d, at, spots):
    s, _, look, _ = window(d, at)
    edge = struct.unpack_from('<f', d, at + 0x48)[0] if look[1] else 0
    result = []
    for p in spots:
        x, y, w, h, a, b = area(d, p + 28)
        if not a and not b: a, b = s[4:]
        result.append((x + s[0] + edge, y + s[1] + edge, w, h, a, b))
    return result

folder = tempfile.mkdtemp(); exe = folder + '/frames.exe'
subprocess.check_call(['gcc', '-m32', '-march=pentium4', '-mfpmath=sse', '-Os', '-fno-strict-aliasing', '-Wall', '-Wextra', '-Werror', '-ffreestanding', '-fno-asynchronous-unwind-tables', *(['-DDLL="ddraw.dll"', '-DROOM=0x1CFD000', '-DPLACE=0x6C7E14', '-DVALUE=(32/9.0f)'] if mod else ['-DSOURCE="../games/COD4/movies/smoke.h"', '-Dbegin=watch_smoke']), '-c', here + '/frames.c', '-o', folder + '/frames.o'])
names = {'kernel32': 'CloseHandle@4 CreateFileA@28 CreateThread@24 ExitProcess@4 GetFileSize@8 GetStdHandle@4 GetTickCount@0 LoadLibraryA@4 ReadFile@20 ReadProcessMemory@20 Sleep@4 VirtualAlloc@16 VirtualFree@12 VirtualQuery@12 WriteFile@20', 'user32': 'CreateWindowExA@48 DispatchMessageA@4 GetMessageA@16 GetSystemMetrics@4 GetWindowLongA@8 SetLayeredWindowAttributes@16 ShowWindow@8 wvsprintfA@12'}
for dll, list_ in names.items():
    open(folder + '/' + dll + '.def', 'w').write('LIBRARY ' + dll + '.dll\nEXPORTS\n' + list_.replace(' ', '\n') + '\n')
    subprocess.check_call(['dlltool', '-m', 'i386', '--as-flags=--32', '-k', '-d', folder + '/' + dll + '.def', '-l', folder + '/lib' + dll + '.a'])
subprocess.check_call(['ld', '-m', 'i386pe', '-s', '--subsystem', 'console', '--image-base', '0x400000', '--disable-dynamicbase', '--enable-stdcall-fixup', '-e', '_start@0', folder + '/frames.o', folder + '/libkernel32.a', folder + '/libuser32.a', '-o', exe])
if mod:
    shutil.copy(mod, folder + '/ddraw.dll')
    if '--borderless' in sys.argv: open(folder + '/COD-Ultrawide-Borderless.txt', 'w').close()
    image = bytearray(open(exe, 'rb').read()); pe = struct.unpack_from('<I', image, 0x3C)[0]
    assert struct.unpack_from('<I', image, pe + 0x50)[0] == 0x1D03000, hex(struct.unpack_from('<I', image, pe + 0x50)[0])
    struct.pack_into('<I', image, pe + 8, 0x473CCEB0)
    open(exe, 'wb').write(image)
first, places1 = zone(0x30000000, 5000)
second, places2 = zone(0x38000000, 65524)
open(folder + '/first.bin', 'wb').write(first); open(folder + '/second.bin', 'wb').write(second)
print(subprocess.check_output([exe], cwd=folder).decode())
bad = 0
def check(ok, text):
    global bad
    bad += not ok; print('ok  ' if ok else 'BAD ', text)
print(len(menus[0][2]), 'sight parts,', len(tints), 'black shades,', len(wanted), 'to change')
half = 240 * 32 / 9
for name, before, places in (('out1.bin', first, places1), ('out2.bin', first, places1), ('out3.bin', second, places2)):
    after = open(folder + '/' + name, 'rb').read(); allowed = set()
    at, spots = places['weaponjavelinhud']
    check(placed(before, at, spots) == placed(after, at, spots), name + ': every sight part is drawn where it was')
    x, y, w, h = area(after, at + 4)[:4]; edge = struct.unpack_from('<f', after, at + 0x48)[0]
    check(struct.unpack_from('<2i', after, at + 0x38) == (0, 3) and x <= -half and x + edge == -427 and x + w - edge == 427 and x + w >= half and y <= -240 and y + h >= 240, name + ': sides are closed from the frame to the edges')
    allowed |= set(range(at + 4, at + 20)) | set(range(at + 0x3C, at + 0x40)) | set(range(at + 0x48, at + 0x4C)) | set(range(at + 0x78, at + 0x88))
    for p in spots: allowed |= set(range(p + 28, p + 32))
    at, spots = places['facemaskoverlay']
    check(placed(after, at, spots) == [(0, 0, 640, 480, 4, 4)] and area(before, at + 4) == area(after, at + 4), name + ': gas mask covers the whole screen')
    allowed |= set(range(spots[0] + 4, spots[0] + 52))
    good = other = 0
    for t, p in zip(tints, places['tints']):
        if t in wanted:
            a, b = area(t, 28), area(after, p + 28)
            good += b == (a[0] - 1000, a[1], a[2] + 2000) + a[3:] and area(after, p + 4)[2] == b[2]
            allowed |= set(range(p + 4, p + 40))
        else: other += after[p:p + 372] != t
    check(good == len(wanted) and not other, '%s: %d shades widened once' % (name, good))
    stray = [i for i in range(len(before)) if before[i] != after[i] and i not in allowed]
    check(not stray and len(before) == len(after), name + ': nothing else changed')
if mod: print(open(folder + '/COD-Ultrawide-COD4.log').read())
print('faults:', bad)
sys.exit(bool(bad))
