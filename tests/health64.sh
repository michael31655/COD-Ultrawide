#!/bin/bash
set -e; cd "$(dirname "$0")/.."; W="$2"; mkdir -p "$W"; export PATH=/c/msys64/mingw64/bin:$PATH
gcc -O1 -Wall -o "$W/cod_standin2.exe" tests/health64.c -Wl,--image-base,0x140000000 -Wl,--disable-dynamicbase -Wl,--disable-high-entropy-va -ld3d11 -ldxgi -luser32 -lpsapi
python -I - "$1" "$W/hid.dll" "${3:-3.5555556}" <<'P'
import sys,struct
b=bytearray(open(sys.argv[1],'rb').read()); t=b'COD-ULTRAWIDE-AW\0\0\0\0'; assert b.count(t)==1; struct.pack_into('<ff',b,b.index(t)+len(t),float(sys.argv[3]),0); n=b'\\s1_sp64_ship.exe'; assert b.count(n)==1; b=b.replace(n,b'\\cod_standin2.exe'); open(sys.argv[2],'wb').write(b)
P
cd "$W"; echo former > COD-Ultrawide-AW.log; timeout 200 ./cod_standin2.exe "R:\\SteamLibrary\\steamapps\\common\\Call of Duty Advanced Warfare\\bink2w64.dll" || echo "exit $?"; L=COD-Ultrawide-AW.log; cat $L
has() { grep -qE "$1" $L && echo "PASS log: $2" || echo "FAIL log: $2"; }
has 'Frames: [0-9]+ per second.*outside Present and [0-9.]+ ms inside\.' "frames and their split"
has 'In the background for [34] seconds' "time in the background"
has 'Memory: game [0-9]+ MB, in RAM [0-9]+ MB, free RAM [0-9]+ MB, video [0-9]+ of [1-9][0-9]+ MB, video in RAM [0-9]+ MB, handles [1-9][0-9]*\. Processor [0-9]+% .*search [0-9]+, settings [0-9]+, in frames [0-9]+, movies 0\.' "memory, processor and our share"
has 'lost the focus\. [1-9][0-9]* frames' "focus lost"
has 'focus again after 3 seconds' "focus back"
has '10 seconds after coming back: [1-9][0-9]* per second, before [1-9]' "ten seconds later"
has 'Screen: 1280 x 360' "first size"; has 'resized its screen, 1 times, last result 0' "resize"; has 'Screen: 1000 x 300' "new size"; has 'Window: 1000 x 300' "new window size"
[ "$(grep -c 'lost the focus' $L)" = 1 ] && echo "PASS log: no window at the front is no loss" || echo "FAIL log: focus lines"
N=$(wc -l < $L); [ "$N" -lt 90 ] && echo "PASS log has $N lines" || echo "FAIL log has $N lines"
[ "$(cat COD-Ultrawide-AW-previous.log)" = former ] && echo "PASS the log of the last start is kept" || echo "FAIL the log of the last start is gone"
