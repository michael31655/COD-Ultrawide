#!/bin/bash
set -e; cd "$(dirname "$0")/.."; W="$2/$1${3:-}"; mkdir -p "$W"; export PATH=/c/msys64/mingw64/bin:$PATH
if [ "$1" = AW ]; then G="R:\\SteamLibrary\\steamapps\\common\\Call of Duty Advanced Warfare"; E=s1_sp64_ship; N=cod_standin2; D=games/AW/ratio; T='COD-ULTRAWIDE-AW\0\0\0\0'; L="seoul_load SHG_Logo english\\chyron_text_seoul sp_menus_bg_main_menu menus_bg_cac crash_jumpHUD lagos_videolog_02 fusion_endlogo"; X=-DAW
else G="R:\\SteamLibrary\\steamapps\\common\\Call of Duty Ghosts"; E=iw6sp64_ship; N=cod_standin1; D=games/Ghosts/movies; T='COD-ULTRAWIDE-GHOSTS-MOVIES\0'; L="startup prologue_load carrier_intro mission_preview_nml satfarm_holo_1"; X=-DGHOSTS; fi
gcc $X -O2 -Wall -o "$W/$N.exe" tests/movies64.c -Wl,--image-base,0x140000000 -Wl,--disable-dynamicbase -Wl,--disable-high-entropy-va -luser32
python -I - "$D/hid.dll" "$W/hid.dll" "$T" "${3:-3.5555556}" "$E" "$N" <<'P'
import sys,struct
b=bytearray(open(sys.argv[1],'rb').read()); t=sys.argv[3].encode().decode('unicode_escape').encode('latin1'); assert b.count(t)==1; o=b.index(t)+len(t)
assert abs(struct.unpack_from('<f',b,o)[0]-16/9)<1e-6; struct.pack_into('<f',b,o,float(sys.argv[4])); n=b'\\'+sys.argv[5].encode()+b'.exe'; assert b.count(n)==1; b=b.replace(n,b'\\'+sys.argv[6].encode()+b'.exe'); open(sys.argv[2],'wb').write(b)
P
F=(); for m in $L; do F+=("$G\\$m.bik"); done
cd "$W"; timeout 100 "./$N.exe" "$G\\bink2w64.dll" "${F[@]}" || echo "exit $?"; cat COD-Ultrawide-*.log | head -${LINES_MAX:-30}
