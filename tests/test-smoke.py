import os, re, struct, subprocess, sys, tempfile, zlib
game = sys.argv[1] if len(sys.argv) > 1 else 'R:/SteamLibrary/steamapps/common/Call of Duty 4'
here = os.path.dirname(os.path.abspath(__file__))
data = zlib.decompressobj().decompress(open(game + '/zone/english/ui.ff', 'rb').read()[12:])
sign = struct.pack('<4f2i', -107, 0, 1708, 480, 0, 0)
items = [m.start() - 4 for m in re.finditer(re.escape(sign + sign), data)]

def zone(base):
    out, places = bytearray(b'\x11' * 5000), []
    for h in items:
        first = data.index(b'\xff' * 88, h + 372) + 88
        item = bytearray(data[h:h + 372])
        out += b'\0' * (-len(out) % 4)
        at = len(out)
        struct.pack_into('<I', item, 336, base + at + 372)
        out += item + b''.join(struct.pack('<I', base + at + 372 + 88 + 12 * k) for k in range(22)) + data[first:first + 264]
        out += b'\x22' * 70001
        places.append(at)
    return bytes(out), places

def left(image, at, base, ms):
    text = ''
    names = {16: '(', 1: ')', 6: '-', 5: '+', 4: '%', 3: '/', 2: '*', 67: 'float(', 27: 'ms('}
    for k in range(22):
        p = struct.unpack_from('<I', image, at + 372 + 4 * k)[0] - base
        kind, what, value = struct.unpack_from('<3i', image, p)
        text += str(value) if kind else names[what]
    text += ')' * (text.count('(') - text.count(')'))
    return eval(text, {'ms': lambda: ms}), text

folder = tempfile.mkdtemp()
exe = folder + '/smoke.exe'
subprocess.check_call(['gcc', '-m32', '-march=pentium4', '-mfpmath=sse', '-Os', '-fno-strict-aliasing', '-Wall', '-Wextra', '-Werror', '-ffreestanding', '-fno-asynchronous-unwind-tables', '-c', here + '/smoke.c', '-o', folder + '/smoke.o'])
names = {'kernel32': 'CloseHandle@4 CreateFileA@28 CreateThread@24 ExitProcess@4 GetFileSize@8 GetStdHandle@4 GetTickCount@0 ReadFile@20 ReadProcessMemory@20 Sleep@4 VirtualAlloc@16 VirtualFree@12 VirtualQuery@12 WriteFile@20', 'user32': 'wvsprintfA@12'}
for dll, list_ in names.items():
    open(folder + '/' + dll + '.def', 'w').write('LIBRARY ' + dll + '.dll\nEXPORTS\n' + list_.replace(' ', '\n') + '\n')
    subprocess.check_call(['dlltool', '-m', 'i386', '--as-flags=--32', '-k', '-d', folder + '/' + dll + '.def', '-l', folder + '/lib' + dll + '.a'])
subprocess.check_call(['ld', '-m', 'i386pe', '-s', '--subsystem', 'console', '--enable-stdcall-fixup', '-e', '_start@0', folder + '/smoke.o', folder + '/libkernel32.a', folder + '/libuser32.a', '-o', exe])
first, places = zone(0x30000000)
second, _ = zone(0x38000000)
open(folder + '/first.bin', 'wb').write(first)
open(folder + '/second.bin', 'wb').write(second)
print(subprocess.check_output([exe], cwd=folder).decode())
bad = 0
screen = (320 - 480 * 32 / 9 / 2, 320 + 480 * 32 / 9 / 2)
for name, base, before in (('out1.bin', 0x30000000, first), ('out2.bin', 0x30000000, first), ('out3.bin', 0x38000000, second)):
    after = open(folder + '/' + name, 'rb').read()
    changed = sum(before[i:i + 4] != after[i:i + 4] for i in range(0, len(before) - 3, 4))
    for at in places:
        y, wide, high = struct.unpack_from('<3f', after, at + 32)
        shown = struct.unpack_from('<3f', after, at + 8)
        gaps, steps, last = 0, set(), None
        for ms in range(0, 400000, 250):
            x, text = left(after, at, base, ms)
            old, _ = left(before, at, base, ms)
            gaps += x > screen[0] or x + wide < screen[1]
            if last is not None:
                move, was = x - last[0], old - last[1]
                if abs(move) < 100 and abs(was) < 100 and abs(move - was) > 1e-6: steps.add(move)
                elif abs(move) >= 100 and abs(abs(move) - 1708) > 5: steps.add(move)
            last = x, old
        fine = (y, wide, high) == (-240, 3416, 960) == shown and not gaps and not steps
        bad += not fine
        if name == 'out1.bin' and at in places[:2]: print(text)
        if not fine: print(name, at, y, wide, high, shown, gaps, list(steps)[:3])
    print(name, len(places), 'layers,', changed, 'numbers changed')
    bad += changed != len(places) * 10
print('faults:', bad)
sys.exit(bool(bad))
