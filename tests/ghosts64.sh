#!/bin/bash
set -e; cd "$(dirname "$0")/.."; export PATH=/c/msys64/mingw64/bin:$PATH
for M in direct list; do for F in 0 90; do
W="$3/$4-$M-$F"; mkdir -p "$W"; rm -f "$W/COD-Ultrawide-FOV-2013.txt"
gcc -O1 -Wall -o "$W/cod_standin1.exe" tests/ghosts64.c -Wl,--image-base,0x140000000 -Wl,--disable-dynamicbase -Wl,--disable-high-entropy-va
python -I - "$1" "$W/hid.dll" "$4" "$F" <<'P'
import sys,struct
b=bytearray(open(sys.argv[1],'rb').read()); t=b'COD-ULTRAWIDE-GHOSTS-MOVIES\0'; assert b.count(t)==1; o=b.index(t)+len(t); struct.pack_into('<ff',b,o,float(sys.argv[3]),float(sys.argv[4])); n=b'\\iw6sp64_ship.exe'; assert b.count(n)==1; b=b.replace(n,b'\\cod_standin1.exe'); open(sys.argv[2],'wb').write(b)
P
D="$(cygpath -m "$2")"; N=0; [ $M = direct ] && N=1; S=65; [ $F = 90 ] && S=90
echo "== $M, installer number $F"; (cd "$W"; timeout 100 ./cod_standin1.exe $M $S "$D/main.lua" "$D/pause.lua" "$D/main_$N.lua" "$D/pause_$N.lua" || echo "exit $?"; cat COD-Ultrawide-Ghosts.log)
done; done
