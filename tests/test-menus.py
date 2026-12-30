import os, re, shutil, struct, subprocess, sys, tempfile, zlib
game = sys.argv[1] if len(sys.argv) > 1 else 'R:/SteamLibrary/steamapps/common/Call of Duty World at War'
mod = sys.argv[2] if len(sys.argv) > 2 else None
here = os.path.dirname(os.path.abspath(__file__))
def unpack(name): return zlib.decompressobj().decompress(open(game + '/zone/english/' + name + '.ff', 'rb').read()[12:])
def area(d, at): return struct.unpack_from('<4f2i', d, at)
smoke, flat, other = [], [], []
for name in ('common', 'ui', 'patch', 'nazi_zombie_factory_patch'):
    d = unpack(name)
    for m in re.finditer(re.escape(struct.pack('<f', -107)), d):
        w = m.start() - 28
        if w < 0 or w + 376 > len(d): continue
        own, look, c = area(d, w + 28), struct.unpack_from('<2i', d, w + 0x38), struct.unpack_from('<4f', d, w + 0x58)
        if area(d, w + 4) != own or own[4:] != (0, 0): continue
        item = bytes(d[w:w + 376])
        if own[:4] == (-107, 0, 1708, 480):
            first = d.index(b'\xff' * 88, w + 376) + 88
            smoke.append((item, bytes(d[first:first + 264])))
        elif own[2] == 854 and look == (3, 0) and (own[1:4:2] in ((0, 64), (0, 66), (420, 70)) and c == (1, 1, 1, 1) or own[1:4:2] == (0, 480) and c[:3] == (0, 0, 0) and abs(c[3] - .275) < 1e-6): flat.append(item)
        else: other.append(item)

def zone(base, pad):
    out, places = bytearray(b'\x11' * pad), ([], [], [])
    for item, steps in smoke:
        at = len(out); places[0].append(at)
        b = bytearray(item); struct.pack_into('<I', b, 0x154, base + at + 376)
        out += b + b''.join(struct.pack('<I', base + at + 464 + 12 * k) for k in range(22)) + steps + b'\x22' * 40000
    for group, spots in ((flat, places[1]), (other, places[2])):
        for item in group: spots.append(len(out)); out += item + b'\x22' * 3700
    return bytes(out), places

def left(d, at, base, ms):
    names = {16: '(', 1: ')', 6: '-', 5: '+', 4: '%', 3: '/', 2: '*', 67: 'float(', 27: 'ms('}
    text = ''
    for k in range(22):
        kind, what, value = struct.unpack_from('<3i', d, struct.unpack_from('<I', d, at + 376 + 4 * k)[0] - base)
        text += str(value) if kind else names[what]
    return eval(text + ')' * (text.count('(') - text.count(')')), {'ms': lambda: ms})

folder = tempfile.mkdtemp(); exe = folder + '/menus.exe'
flags = ['-DDLL="faultrep.dll"', '-DROOM=0x4B0B000', '-DPLACE=0x8AFAC0', '-DVALUE=(16/9.0f)'] if mod else ['-DSOURCE="../games/WaW/ratio/menus.h"', '-Dbegin=watch_menus']
subprocess.check_call(['gcc', '-m32', '-march=pentium4', '-mfpmath=sse', '-Os', '-fno-strict-aliasing', '-Wall', '-Wextra', '-Werror', '-ffreestanding', '-fno-asynchronous-unwind-tables', *flags, '-c', here + '/frames.c', '-o', folder + '/menus.o'])
names = {'kernel32': 'CloseHandle@4 CreateFileA@28 CreateThread@24 ExitProcess@4 GetFileSize@8 GetStdHandle@4 GetTickCount@0 LoadLibraryA@4 ReadFile@20 ReadProcessMemory@20 Sleep@4 VirtualAlloc@16 VirtualFree@12 VirtualQuery@12 WriteFile@20', 'user32': 'CreateWindowExA@48 DispatchMessageA@4 GetMessageA@16 GetSystemMetrics@4 GetWindowLongA@8 SetLayeredWindowAttributes@16 ShowWindow@8 wvsprintfA@12'}
for dll, list_ in names.items():
    open(folder + '/' + dll + '.def', 'w').write('LIBRARY ' + dll + '.dll\nEXPORTS\n' + list_.replace(' ', '\n') + '\n')
    subprocess.check_call(['dlltool', '-m', 'i386', '--as-flags=--32', '-k', '-d', folder + '/' + dll + '.def', '-l', folder + '/lib' + dll + '.a'])
subprocess.check_call(['ld', '-m', 'i386pe', '-s', '--subsystem', 'console', '--image-base', '0x400000', '--disable-dynamicbase', '--enable-stdcall-fixup', '-e', '_start@0', folder + '/menus.o', folder + '/libkernel32.a', folder + '/libuser32.a', '-o', exe])
if mod:
    shutil.copy(mod, folder + '/faultrep.dll')
    if '--borderless' in sys.argv: open(folder + '/COD-Ultrawide-Borderless.txt', 'w').close()
    image = bytearray(open(exe, 'rb').read()); pe = struct.unpack_from('<I', image, 0x3C)[0]
    assert struct.unpack_from('<I', image, pe + 0x50)[0] == 0x4B11000, hex(struct.unpack_from('<I', image, pe + 0x50)[0])
    struct.pack_into('<I', image, pe + 8, 0x4AEA1F46)
    open(exe, 'wb').write(image)
first, places1 = zone(0x30000000, 5000)
second, places2 = zone(0x38000000, 65524)
open(folder + '/first.bin', 'wb').write(first); open(folder + '/second.bin', 'wb').write(second)
print(subprocess.check_output([exe], cwd=folder).decode())
print(len(smoke), 'smoke layers,', len(flat), 'bars and shades,', len(other), 'other parts')
bad, edge = 0, (320 - 240 * 32 / 9, 320 + 240 * 32 / 9)
def check(ok, text):
    global bad
    bad += not ok; print('ok  ' if ok else 'BAD ', text)
for name, before, places, base in (('out1.bin', first, places1, 0x30000000), ('out2.bin', first, places1, 0x30000000), ('out3.bin', second, places2, 0x38000000)):
    after = open(folder + '/' + name, 'rb').read(); allowed = set(); good = True; speeds = set()
    for at in places[0]:
        good &= area(after, at + 28) == (-107, -240, 3416, 960, 0, 0)
        spots = [left(after, at, base, ms) for ms in range(0, 200000, 125)]
        good &= max(spots) <= edge[0] and min(spots) + 3416 >= edge[1]
        speeds |= {round(b - a, 3) for a, b in zip(spots, spots[1:])}
        speeds |= {round(left(before, at, base, ms + 125) - left(before, at, base, ms), 3) for ms in range(0, 40000, 125)}
        allowed |= set(range(at + 4, at + 44)) | set(range(at + 464, at + 728))
    print(name, 'speeds', speeds)
    check(good and len(smoke) == len(places[0]) > 0, name + ': smoke covers the whole screen at every moment')
    good = True
    for at in places[1]:
        a, b = area(before, at + 28), area(after, at + 28)
        good &= b == (a[0] - 1000, a[1], a[2] + 2000) + a[3:] and b[0] < edge[0] and b[0] + b[2] > edge[1] and area(after, at + 4) == b
        allowed |= set(range(at + 4, at + 44))
    check(good, name + ': bars and shades reach both edges, height unchanged')
    check(len(before) == len(after) and not [i for i in range(len(before)) if before[i] != after[i] and i not in allowed], name + ': nothing else changed')
if mod: print(open(folder + '/COD-Ultrawide-WaW.log').read())
print('faults:', bad)
sys.exit(bool(bad))
