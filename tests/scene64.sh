#!/bin/bash
set -e; cd "$(dirname "$0")/.."; W="$4/$5"; mkdir -p "$W"; export PATH=/c/msys64/mingw64/bin:$PATH
G="R:\\SteamLibrary\\steamapps\\common\\Call of Duty Ghosts"
gcc -O1 -Wall -o "$W/cod_standin1.exe" tests/scene64.c -Wl,--image-base,0x140000000 -Wl,--disable-dynamicbase -Wl,--disable-high-entropy-va -ld3d11 -ldxgi -luser32
python -I - "$1" "$W/hid.dll" "$5" <<'P'
import sys,struct
b=bytearray(open(sys.argv[1],'rb').read()); t=b'COD-ULTRAWIDE-GHOSTS-MOVIES\0'; assert b.count(t)==1; o=b.index(t)+len(t); struct.pack_into('<f',b,o,float(sys.argv[3])); n=b'\\iw6sp64_ship.exe'; assert b.count(n)==1; b=b.replace(n,b'\\cod_standin1.exe'); open(sys.argv[2],'wb').write(b)
P
S="$(cygpath -w "$2")"; P="$(cygpath -w "$3")"; cd "$W"; timeout 100 ./cod_standin1.exe "$G\\bink2w64.dll" "$G\\prologue_load.bik" "$S" "$P" "$5" || echo "exit $?"; cat COD-Ultrawide-Ghosts.log
