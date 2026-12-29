# Turns movie.s into the bytes in COD2-Ultrawide.cs. Needs MSYS2 GCC's as, ld and objcopy on the path.
import os, subprocess, tempfile
here = os.path.dirname(os.path.abspath(__file__))
def build():
    with tempfile.TemporaryDirectory() as t:
        o, e, b = (os.path.join(t, x) for x in ('m.o', 'm.exe', 'm.bin'))
        subprocess.check_call(['as', '--32', '-o', o, os.path.join(here, 'movie.s')])
        subprocess.check_call(['ld', '-m', 'i386pe', '--image-base', '0x10000000', '-Ttext', '0x1010B500', '-e', '0', '-o', e, o])
        subprocess.check_call(['objcopy', '-O', 'binary', '-j', '.text', e, b])
        return open(b, 'rb').read().rstrip(b'\x90\xff\0')
if __name__ == '__main__':
    code = build(); assert code[-1] == 0xc3
    print('// %d bytes' % len(code)); print(',\n'.join('        ' + ', '.join('0x%02X' % x for x in code[i:i + 20]) for i in range(0, len(code), 20)))
