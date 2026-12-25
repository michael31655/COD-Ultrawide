"""Reads a 64-bit game EXE and reports what an ultrawide mod needs to know. It never changes the EXE.

Usage:  python profile.py <game.exe>                       report only
        python profile.py <game.exe> --write mod/profile.rs   also save the constants for the DLL
        python profile.py <game.exe> --check <dll source.rs>  compare the constants in a DLL source

--write accepts only h1_sp64_ship.exe, the campaign EXE of Modern Warfare Remastered. --build sets
the Steam build when there is no Steam manifest to read it from."""
import argparse, datetime, hashlib, math, os, re, struct, sys
from bisect import bisect_right
from collections import Counter

CAMPAIGN = 'h1_sp64_ship.exe'
PAGE = 0x1000
RATIOS = [('16:9', 0x3FE38E39), ('16:9 rounded down', 0x3FE38E38), ('16:9 rounded up', 0x3FE38E3A),
          ('21:9', 0x40155555), ('64:27', 0x4017B426), ('43:18', 0x4018E38E)]
# What Steam offered on December 25, 2026, before the game was installed. Only a hint, never a constant.
EXPECTED_SIZE, EXPECTED_BUILD = 20213128, '4038607'
# The value the mod changes: 64:27, the likely limit of the game's own 21:9 support.
TARGET = 0x4017B426
DOUBLE = struct.pack('<Q', 0x3FFC71C71C71C71C)
# Names to leave alone: ReShade and other graphics or controller mods use them, dxgi.dll on this project's test PC too.
AVOID = re.compile(r'(dxgi|d3d\d+|opengl32|xinput.*)\.dll')
PREFER = ['hid.dll', 'dsound.dll']


def entropy(data):
    return -sum(c / len(data) * math.log2(c / len(data)) for c in Counter(data).values()) if data else 0.0


def group(value, digits=0):
    """Hexadecimal in the form used by the DLL sources: 0x2EF_C600."""
    text = f'{value:0{digits}X}'
    head = len(text) % 4
    return '0x' + '_'.join(([text[:head]] if head else []) + [text[i:i + 4] for i in range(head, len(text), 4)])


class Exe:
    def __init__(self, path):
        with open(path, 'rb') as f:
            self.data = d = f.read()
        if d[:2] != b'MZ':
            raise SystemExit('Not a program: the file does not start with MZ. Steam may still be downloading it.')
        pe, = struct.unpack_from('<I', d, 60)
        if d[pe:pe + 4] != b'PE\0\0' or struct.unpack_from('<H', d, pe + 24)[0] != 0x20B:
            raise SystemExit('Not a 64-bit Windows program.')
        self.pe = pe
        count, self.stamp = struct.unpack_from('<HI', d, pe + 6)
        optional, = struct.unpack_from('<H', d, pe + 20)
        o = pe + 24
        self.entry, = struct.unpack_from('<I', d, o + 16)
        self.base, = struct.unpack_from('<Q', d, o + 24)
        self.image, = struct.unpack_from('<I', d, o + 56)
        self.checksum, = struct.unpack_from('<I', d, o + 64)
        self.flags, = struct.unpack_from('<H', d, o + 70)
        n, = struct.unpack_from('<I', d, o + 108)
        self.dirs = [struct.unpack_from('<II', d, o + 112 + 8 * i) for i in range(min(n, 16))]
        self.dirs += [(0, 0)] * (16 - len(self.dirs))
        self.sections = []
        for i in range(count):
            s = o + optional + 40 * i
            vs, va, rs, rp = struct.unpack_from('<IIII', d, s + 8)
            self.sections.append((d[s:s + 8].rstrip(b'\0').decode('latin-1'), va, vs or rs, rp, rs))

    def section(self, name):
        return next((s for s in self.sections if s[0] == name), None)

    def raw(self, s):
        return self.data[s[3]:s[3] + s[4]]

    def offset(self, rva):
        for _, va, _, rp, rs in self.sections:
            if va <= rva < va + rs:
                return rp + rva - va
        return None

    def text(self, rva):
        at = self.offset(rva)
        return None if at is None else self.data[at:self.data.index(b'\0', at)].decode('latin-1')

    def relocated(self, start, stop):
        """Addresses in a range that Windows may adjust while loading, if the EXE can load elsewhere."""
        places, (rva, size) = set(), self.dirs[5]
        at = self.offset(rva) if rva else None
        end = (at or 0) + size
        while at is not None and at + 8 <= end:
            page, length = struct.unpack_from('<II', self.data, at)
            if length < 8:
                break
            if start <= page < stop:
                places.update(page + (v & 0xFFF) for v in struct.unpack_from(f'<{(length - 8) // 2}H', self.data, at + 8) if v >> 12)
            at += length
        return places

    def imports(self, directory=1):
        found, (rva, _) = {}, self.dirs[directory]
        at = self.offset(rva) if rva else None
        step, name_at, table_at = (20, 12, 0) if directory == 1 else (32, 4, 16)
        while at is not None:
            entry = struct.unpack_from(f'<{step // 4}I', self.data, at)
            if not entry[name_at // 4]:
                break
            names = found.setdefault(self.text(entry[name_at // 4]) or '?', [])
            thunk = self.offset(entry[table_at // 4] or (entry[4] if directory == 1 else 0))
            while thunk is not None:
                value, = struct.unpack_from('<Q', self.data, thunk)
                if not value:
                    break
                names.append(value & 0xFFFF if value >> 63 else self.text((value & 0x7FFFFFFF) + 2) or '?')
                thunk += 8
            at += step
        return found

    def load_flags(self):
        """Limits on where Windows looks for the EXE's imported DLLs. 0 means none."""
        at = self.offset(self.dirs[10][0]) if self.dirs[10][0] else None
        if at is None or struct.unpack_from('<I', self.data, at)[0] < 0x50:
            return 0
        return struct.unpack_from('<H', self.data, at + 0x4E)[0]

    def typical(self, name):
        """Median page entropy. Above 7.4 is encrypted. Program code is about 6, data about 5."""
        raw = self.raw(self.section(name))
        pages = sorted(entropy(raw[i:i + PAGE]) for i in range(0, len(raw), PAGE))
        return pages[len(pages) // 2] if pages else 0

    def aligned(self, name, value):
        """Addresses of a 4-byte value at every multiple of 4 in a section."""
        s, pattern, found = self.section(name), struct.pack('<I', value), []
        raw = self.raw(s)
        at = raw.find(pattern)
        while at >= 0:
            if (s[1] + at) % 4 == 0:
                found.append(s[1] + at)
            at = raw.find(pattern, at + 1)
        return found

    def file_version(self):
        at = self.data.find(struct.pack('<II', 0xFEEF04BD, 0x10000))
        if at < 0:
            return 'none'
        high, low = struct.unpack_from('<II', self.data, at + 8)
        return f'{high >> 16}.{high & 0xFFFF}.{low >> 16}.{low & 0xFFFF}'

    def real_checksum(self):
        d = self.data + bytes(-len(self.data) % 4)
        total = sum(memoryview(d).cast('I')) - self.checksum
        while total >> 16:
            total = (total & 0xFFFF) + (total >> 16)
        return total + len(self.data)


def samples(exe, name):
    """Twelve encrypted 16-byte samples of a section, one from each twelfth, that Windows leaves alone.
    Uses the same choices as the earlier builds, so their constants come out again: the highest-entropy
    page for an EXE without relocations (Infinite Warfare), else the first suitable page (Black Ops III)."""
    _, va, _, _, size = exe.section(name)
    data, relocated, chosen = exe.raw(exe.section(name)), exe.relocated(va, va + size), []
    for k in range(12):
        pages = [p for p in range(-(-k * size // 12 // PAGE), -(-(k + 1) * size // 12 // PAGE))
                 if (p + 1) * PAGE <= size and relocated.isdisjoint(range(va + p * PAGE + 0x1F8, va + p * PAGE + 0x210))]
        scores = {p: entropy(data[p * PAGE:(p + 1) * PAGE]) for p in pages}
        pages = [p for p in pages if scores[p] > 7.6]
        if not pages:
            continue
        if name == '.text':
            # Padding and some code are plain there, so the 256 bytes around a sample must all look encrypted.
            at = next((i for p in pages for i in range(p * PAGE + 0x200, p * PAGE + 0xE00, 16)
                       if entropy(data[i - 120:i + 136]) > 7 and b'\xCC\xCC' not in data[i - 120:i + 136]
                       and relocated.isdisjoint(range(va + i - 8, va + i + 16))), None)
            if at is None:
                continue
        elif exe.dirs[5][0]:
            at = pages[0] * PAGE + 0x200
        else:
            page = max(pages, key=scores.get) * PAGE
            good = [i for i in range(page + 0x200, page + PAGE, 16) if 0 not in data[i:i + 16] and len(set(data[i:i + 16])) > 13]
            at = good[0] if good else page + 0x200
        chosen.append((va + at, struct.unpack_from('<4I', data, at)))
    return chosen


def constants(exe, source='.rdata'):
    """With readable .rdata the samples come from .text, and the value to change is already known."""
    text, rdata, data = (exe.section(n) for n in ('.text', '.rdata', '.data'))
    found = {'STAMP': exe.stamp, 'IMAGE': exe.image, 'TEXT': text[1:3], 'RDATA': rdata[1:3], 'DATA': data[1:3],
             'DATA_STORED': (data[1], min(data[2], data[4])), 'STORED': samples(exe, source)}
    places = exe.aligned('.rdata', TARGET) if source == '.text' else []
    if len(places) == 1:
        found.update(TARGET=TARGET, TARGET_RVA=places[0])
    return found


def rust(c):
    lines = [f'const {n}: u32 = {group(c[n], 8)};' for n in ('STAMP', 'IMAGE')]
    lines += [f'const {n}: (usize, usize) = ({group(c[n][0])}, {group(c[n][1])});' for n in ('TEXT', 'RDATA', 'DATA', 'DATA_STORED')]
    if 'TARGET' in c:
        lines += [f'const TARGET: u32 = {group(c["TARGET"], 8)};', f'const TARGET_RVA: usize = {group(c["TARGET_RVA"])};']
    lines.append('const STORED: [(usize, [u32; 4]); 12] = [')
    lines += [f'    (0x{at:X}, [{", ".join(f"0x{v:08X}" for v in values)}]),' for at, values in c['STORED']]
    return '\n'.join(lines + ['];'])


def steam(path):
    """Build number and state from Steam's manifest for this game folder, if there is one."""
    parts = os.path.normpath(path).split(os.sep)
    low = [p.lower() for p in parts]
    if 'steamapps' not in low:
        return None, None
    i = low.index('steamapps')
    if low[i + 1] == 'downloading':
        raise SystemExit("This file is in Steam's download folder and may be incomplete. Wait until the game is installed.")
    root, folder, found = os.sep.join(parts[:i + 1]), low[i + 2], []
    for name in os.listdir(root):
        if name.startswith('appmanifest_') and name.endswith('.acf'):
            with open(os.path.join(root, name), encoding='utf-8', errors='replace') as f:
                values = dict(re.findall(r'^\t"(\w+)"\t+"([^"]*)"', f.read(), re.M))
            if values.get('installdir', '').lower() == folder:
                found.append((values.get('name', '?'), values.get('appid', '?'), values.get('buildid', '0'), int(values.get('StateFlags', 0))))
    for name, app, build, state in found:
        print(f'Steam: {name}, app {app}, build {build}, state {state}' + ('' if state & 4 else ' (NOT fully installed)') + (' (update pending)' if state & 6 == 6 else ''))
    # Campaign and multiplayer can be separate apps in one folder. Use the campaign's.
    found = [f for f in found if 'multiplayer' not in f[0].lower()] or found
    return (found[0][2], bool(found[0][3] & 4)) if found else (None, None)


def exports(path):
    exe = Exe(path)
    rva = exe.dirs[0][0]
    return struct.unpack_from('<I', exe.data, exe.offset(rva) + 20)[0] if rva else 0


def candidates(imports, folder):
    import winreg
    with winreg.OpenKey(winreg.HKEY_LOCAL_MACHINE, r'SYSTEM\CurrentControlSet\Control\Session Manager\KnownDLLs') as key:
        fixed = {str(winreg.EnumValue(key, i)[1]).lower() for i in range(winreg.QueryInfoKey(key)[1])}
    fixed |= {'ntdll.dll', 'kernelbase.dll'}
    system, result = os.path.join(os.environ['SystemRoot'], 'System32'), []
    for dll, names in imports.items():
        low = dll.lower()
        if low in fixed or AVOID.fullmatch(low) or low.startswith(('api-ms-', 'ext-ms-')) or not os.path.exists(os.path.join(system, low)):
            continue
        numbers = sum(isinstance(n, int) for n in names)
        note = f'{len(names)} used, {numbers} by number, Windows exports {exports(os.path.join(system, low))}'
        if os.path.exists(os.path.join(folder, low)):
            note += ', ALREADY A FILE IN THE GAME FOLDER'
        result.append((low, numbers, note))
    return sorted(result, key=lambda c: (PREFER.index(c[0]) if c[0] in PREFER else len(PREFER), c[0]))


def show_ratios(exe):
    print('\nPlain 16:9 values on disk')
    starts = sorted((s[3], s) for s in exe.sections if s[4])
    in_rdata = 0
    for label, pattern in [(n, struct.pack('<I', v)) for n, v in RATIOS] + [('16:9 double', DOUBLE)]:
        at, hits = exe.data.find(pattern), {}
        while at >= 0:
            i = bisect_right(starts, (at, ('\x7f',))) - 1
            s = starts[i][1] if i >= 0 else None
            inside = s and at < s[3] + s[4]
            name = f'{s[0]} at 0x{s[1]:X}' if inside else 'outside sections'
            hits.setdefault(name, []).append((s[1] + at - s[3] if inside else at, at))
            at = exe.data.find(pattern, at + 1)
        print(f'  {label}: {sum(map(len, hits.values()))}')
        for name, places in hits.items():
            # Four unlikely bytes still turn up by chance in tens of megabytes. Real constants are aligned.
            print(f'    {name}: ' + ' '.join(f'0x{r:X}{"" if r % 4 == 0 else " (unaligned)"}' for r, _ in places[:12]) + (' ...' if len(places) > 12 else ''))
            if pattern == struct.pack('<I', RATIOS[0][1]) and name.startswith('.rdata'):
                in_rdata += sum(r % 4 == 0 for r, _ in places)
    return in_rdata


def compare(source, found):
    """Checks constants already in a DLL source against this EXE."""
    with open(source, encoding='utf-8') as f:
        text = f.read()
    number, bad = (lambda t: int(t.replace('_', ''), 16)), 0
    print(f'\nComparison with {os.path.basename(source)}')
    for name in ('STAMP', 'IMAGE', 'TEXT', 'RDATA', 'DATA', 'DATA_STORED') + (('TARGET', 'TARGET_RVA') if 'TARGET' in found[0] else ()):
        m = re.search(rf'^const {name}: [^=]+= (.+?);', text, re.M)
        if not m:
            print(f'  {name}: not in that source')
            continue
        have = tuple(map(number, re.findall(r'0x[0-9A-Fa-f_]+', m[1])))
        want = found[0][name] if isinstance(found[0][name], tuple) else (found[0][name],)
        bad += have != want
        print(f'  {name}: {"same" if have == want else "MISMATCH, source has " + m[1]}')
    have = [(number(a), tuple(map(number, v.split(',')))) for a, v in re.findall(r'\((0x[0-9A-Fa-f_]+), \[([^\]]+)\]\)', text)]
    exe, same = found[1], have == found[0]['STORED']
    good = sum((at := exe.offset(a)) is not None and struct.unpack_from('<4I', exe.data, at) == v for a, v in have)
    print(f'  STORED: {len(have)} samples, ' + ('identical list' if same else 'DIFFERENT CHOICE of samples') + f', {good} of {len(have)} match this EXE')
    bad += not same
    return bad, good == len(have) and len(have) > 0


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('exe'), p.add_argument('--write'), p.add_argument('--check'), p.add_argument('--build')
    a = p.parse_args()
    path = os.path.abspath(a.exe)
    name, folder, problems = os.path.basename(path), os.path.dirname(path), []
    if a.write:
        if name.lower() != CAMPAIGN:
            raise SystemExit(f'--write only accepts {CAMPAIGN}. Multiplayer and other games must never get a profile.')
        if os.path.dirname(os.path.abspath(a.write)).lower() == folder.lower() or not a.write.endswith('.rs'):
            raise SystemExit('--write needs a .rs file outside the game folder.')
    print(f'File: {name}')
    build, installed = steam(path)
    if installed is False:
        raise SystemExit('Steam has not finished installing this game. The file was not opened. Try again when it is complete.')
    build = a.build or build
    if not re.fullmatch(r'[\w-]+', build or '') or build == '0':
        build = None
        if a.write:
            problems.append('the Steam build is unknown. Pass it with --build')
    exe = Exe(path)
    if name.lower() == CAMPAIGN and not a.build and (len(exe.data) != EXPECTED_SIZE or build != EXPECTED_BUILD):
        print(f'NOTE: expected {EXPECTED_SIZE} bytes and Steam build {EXPECTED_BUILD}. The game may have been updated since.')
    digest = hashlib.sha256(exe.data).hexdigest().upper()
    print(f'Size: {len(exe.data)}\nSHA-256: {digest}\nFile version: {exe.file_version()}')
    print(f'Timestamp: 0x{exe.stamp:08X} ({datetime.datetime.fromtimestamp(exe.stamp, datetime.timezone.utc):%Y-%m-%d %H:%M} UTC, if it is a date)')
    print(f'Image base: 0x{exe.base:X}, ' + ('loads at a random address' if exe.flags & 0x40 and exe.dirs[5][0] else 'fixed') + f'\nSizeOfImage: 0x{exe.image:X}')
    real = exe.real_checksum()
    print('Checksum: ' + ('matches the header' if real == exe.checksum else 'none in the header' if not exe.checksum else
          f'DOES NOT MATCH (header 0x{exe.checksum:X}, file 0x{real:X}). The file is edited or incomplete.'))
    if exe.checksum and real != exe.checksum:
        problems.append('the checksum is wrong, so the file is edited or incomplete')
    print('\nSections           address  memory size  stored size  entropy')
    for s in exe.sections:
        raw = exe.raw(s)
        print(f'  {s[0]:<9}{s[1]:>#15x}{s[2]:>#13x}{s[4]:>#13x}{entropy(raw):>9.2f}' + ('  program starts here' if s[1] <= exe.entry < s[1] + s[2] else ''))
        if s[0] in ('.text', '.rdata') and any(not any(raw[i:i + 0x10000]) for i in range(0, len(raw) - 0xFFFF, 0x10000)):
            problems.append(f'{s[0]} has a large empty area, so the download may be incomplete')
    print(f'.bind section (Steam wrapper): {"YES" if exe.section(".bind") else "no"}')
    in_rdata = show_ratios(exe)

    imports, delayed = exe.imports(), exe.imports(13)
    print('\nImports' + ('' if imports else ': none readable'))
    for dll, names in imports.items():
        print(f'  {dll} ({len(names)}): ' + ', '.join(f'#{n}' if isinstance(n, int) else n for n in names[:14]) + (' ...' if len(names) > 14 else ''))
    if delayed:
        print('  Loaded later, on first use: ' + ', '.join(delayed))
    print('\nPossible mod file names (imported, in System32, not in Windows\' KnownDLLs list; DirectX and XInput names left out)')
    options = candidates(imports, folder)
    for low, numbers, note in options:
        print(f'  {low}: {note}')
    if not options:
        print('  none')
    if options and options[0][0] == 'hid.dll' and not options[0][1]:
        print('hid.dll is imported by name only and is not in KnownDLLs, so mod/hid.rs fits as it is.')
    else:
        print('hid.dll does NOT fit as it is. ' + (f'Next choice: {options[0][0]}. ' if options else '') + 'See "If the game does not import hid.dll" in README.md.')
        if a.write:
            problems.append('the game does not import hid.dll by name, which mod/hid.rs relies on')

    if exe.load_flags():
        problems.append(f'the EXE limits where Windows looks for DLLs (0x{exe.load_flags():X}), so a file in the game folder may be ignored')

    status, source = 0, None
    if not all(exe.section(n) for n in ('.text', '.rdata', '.data')):
        problems.append('.text, .rdata or .data is missing')
    else:
        code, middle = exe.typical('.text'), exe.typical('.rdata')
        print(f'\n.rdata: typical page entropy {middle:.2f}, so it looks ' + ('READABLE on disk.' if middle < 7 else 'encrypted on disk.'))
        print(f'.text: typical page entropy {code:.2f}, so it looks ' + ('encrypted on disk.' if code > 7.4 else 'READABLE on disk.'))
        if middle >= 7:
            source = '.rdata'
            if name.lower() == CAMPAIGN:
                problems.append('.rdata is encrypted, so the value to change cannot be found on disk. mod/hid.rs needs readable .rdata')
        else:
            print(f'An EXE edit may be simpler than a DLL, as with Ghosts. Aligned 16:9 values in .rdata: {in_rdata}. '
                  'Check that Steam still starts an edited copy: World at War did not.')
            if code > 7.4:
                source, places = '.text', exe.aligned('.rdata', TARGET)
                print('LAYOUT: readable .rdata with encrypted .text. Only the running game shows which value its code reads. '
                      'The encrypted samples below come from .text.')
                if len(places) != 1:
                    problems.append(f'64:27, the value mod/hid.rs changes, occurs {len(places)} times in .rdata instead of once')
            else:
                problems.append('.rdata and .text are both readable, so there are no encrypted samples to wait for')
    if source:
        c = constants(exe, source)
        if len(c['STORED']) != 12:
            problems.append(f'only {len(c["STORED"])} of 12 encrypted samples were found')
        print('\nConstants for the DLL\n' + rust(c))
        if a.check:
            bad, valid = compare(a.check, (c, exe))
            print('  Result: ' + ('all constants reproduced' if not bad else 'NOT identical, but every sample in the source is right for this EXE' if valid else 'NOT identical'))
            status = 1 if bad else 0
    elif a.check:
        print('\nNothing to compare: no constants for this EXE.')
        status = 1
    for text in dict.fromkeys(problems):
        print(f'PROBLEM: {text}.')
    if a.write:
        if problems:
            raise SystemExit('No profile written.')
        with open(a.write, 'w', encoding='utf-8', newline='\n') as f:
            f.write(f'// GAME PROFILE. The only place for constants of one version of {CAMPAIGN}.\n'
                    f'// Written by profile.py. Do not edit by hand. Read by mod/hid.rs and by build.ps1.\n'
                    f'const PROFILED: bool = true;\nconst STEAM_BUILD: &str = "{build}";\nconst EXE_SIZE: usize = {len(exe.data)};\n'
                    f'const EXE_SHA256: &str = "{digest}";\n{rust(c)}\n')
        print(f'\nProfile written to {os.path.basename(a.write)}.')
    sys.exit(status)


if __name__ == '__main__':
    main()
