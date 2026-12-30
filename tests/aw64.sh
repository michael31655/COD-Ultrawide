#!/bin/bash
set -e; cd "$(dirname "$0")/.."; W="$3/$4"; mkdir -p "$W"; export PATH=/c/msys64/mingw64/bin:$PATH
G="R:\\SteamLibrary\\steamapps\\common\\Call of Duty Advanced Warfare"
gcc -O1 -Wall -o "$W/cod_standin2.exe" tests/aw64.c -Wl,--image-base,0x140000000 -Wl,--disable-dynamicbase -Wl,--disable-high-entropy-va -ld3d11 -ldxgi -luser32
python -I - "$1" "$W/hid.dll" "$4" <<'P'
import sys,struct
b=bytearray(open(sys.argv[1],'rb').read()); t=b'COD-ULTRAWIDE-AW\0\0\0\0'; assert b.count(t)==1; o=b.index(t)+len(t); struct.pack_into('<ff',b,o,float(sys.argv[3]),90); n=b'\\s1_sp64_ship.exe'; assert b.count(n)==1; b=b.replace(n,b'\\cod_standin2.exe'); open(sys.argv[2],'wb').write(b)
P
S="$(cygpath -w "$2")"; cd "$W"; timeout 170 ./cod_standin2.exe "$G\\bink2w64.dll" "$S" "$4" "$5/ui_lui_cod.lua" "$5/ui_lui_advancedvideo.lua" "$5/ui_lui_pcoptions.lua" || echo "exit $?"; cat COD-Ultrawide-AW.log
L=$(wc -l < COD-Ultrawide-AW.log); [ "$L" -lt 75 ] && echo "PASS log has $L lines" || echo "FAIL log has $L lines"
