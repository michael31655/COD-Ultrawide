# Builds the stand-in and runs it beside the layer. No game files are used and no window is shown.
set -e; cd "$(dirname "$0")/.."; export PATH="/c/msys64/mingw64/bin:$PATH"; W="${TEMP}/bo3layer"; rm -rf "${W:?}"; mkdir -p "$W"
gcc -O2 -Ibin/gen test/standin.c -o "$W/standin.exe" -ldxgi -ldxguid -luser32 -lm; cp bin/d3d11.dll "$W/"
run() { echo "== $1: $2 $3"; ( cd "$W"; env $2 $3 timeout 60 ./standin.exe "$1" ) || echo "EXIT $?"; }
gcc -O2 -Wall -Wno-misleading-indentation "-DHUD=\"../hud.h\"" test/icons.c -o "$W/icons.exe" -lm; echo "== moving icons in the safehouse"; "$W/icons.exe" 100 || { echo "WRONG: icons jump"; exit 1; }
O=COD_UW_TEST_OFF=1; P=COD_UW_TEST_POINTER=1; C=COD_UW_TEST_CAPTURE=1
run g $O; run gf $P; run g1f $P; run w1f $P; run gn $P; run gf COD_UW_TEST_ICONS=1; run w1f COD_UW_TEST_ICONS=1; run gfx COD_UW_TEST_ICONS=1; grep "found late" "$W"/*.log; run gfb; grep -E "HUD writes|resting" "$W"/*.log; run gfv; run gfvo; run gnv; run gfvr; run gfz; run gfk; run gfkh; run w1fkh; run gfjh; run gnkh; run gfm; run w1fm; run gnm; run gnc; run gc $O; run gfc; grep -h "16:9 scene" "$W"/*.log || true; run gfs COD_UW_TEST_SOON=1; (grep -c "" "$W"/*trace*; head -14 "$W"/*trace*) || true; grep -E "Recording|No 3D|shape" "$W"/*.log
# The released build must ignore a request to record. The recorder build ("build.sh recorder", then "test/run.sh recorder") is checked in full.
run gf $C; if [ -z "$1" ]; then cat "$W"/*.log; ls "$W"/*frame* "$W"/*trace* 2>/dev/null && { echo "WRONG: the released build made recordings"; exit 1; }; echo "no recordings, as it should be"; exit 0; fi
cat "$W"/*.log; ls -l "$W" | awk '{print $5, $9}'; grep -E "camera|inverse" "$W"/COD-Ultrawide-BO3-frame-1.csv | head; python -c "import sys;from PIL import Image;im=Image.open(sys.argv[1]);print('picture',im.size)" "$(cygpath -w "$W")/COD-Ultrawide-BO3-frame-1.bmp"
python -I test/read_hud.py "$(cygpath -w "$W")/COD-Ultrawide-BO3-frame-1.hud"
