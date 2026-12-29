import os, subprocess, tempfile
here = os.path.dirname(os.path.abspath(__file__))
def build():
    with tempfile.TemporaryDirectory() as t:
        o, e, b = (os.path.join(t, x) for x in ('f.o', 'f.exe', 'f.bin'))
        subprocess.check_call(['as', '--32', '-o', o, os.path.join(here, 'fov.s')])
        subprocess.check_call(['ld', '-m', 'i386pe', '--image-base', '0x10000000', '-Ttext', '0x1010B600', '-e', '0', '-o', e, o])
        subprocess.check_call(['objcopy', '-O', 'binary', '-j', '.text', e, b])
        code = open(b, 'rb').read()
        return code[:code.index(b'cg_fov\0') + 7]
if __name__ == '__main__':
    code = build()
    print(',\n'.join('        ' + ', '.join('0x%02X' % x for x in code[i:i + 20]) for i in range(0, len(code), 20)))
