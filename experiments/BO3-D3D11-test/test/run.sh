# Builds the stand-in and runs it beside the layer. No game files are used and no window is shown.
set -e; cd "$(dirname "$0")/.."; export PATH="/c/msys64/mingw64/bin:$PATH"; W="${TEMP}/bo3layer"; rm -rf "$W"; mkdir -p "$W"
gcc -O2 -Ibin/gen test/standin.c -o "$W/standin.exe" -ldxgi -ldxguid -luser32 -lm; cp bin/d3d11.dll "$W/"
run() { echo "== $1: $2 $3"; ( cd "$W"; env $2 $3 timeout 60 ./standin.exe "$1" ) || echo "EXIT $?"; }
O=COD_UW_TEST_OFF=1; P=COD_UW_TEST_POINTER=1; C=COD_UW_TEST_CAPTURE=1
run g $O; run gf $P; run g1f $P; run w1f $P; run gn $P; run gf COD_UW_TEST_ICONS=1; run w1f COD_UW_TEST_ICONS=1; run gfv; run gfvo; run gnv; run gfs COD_UW_TEST_SOON=1; grep -E "Recording|No 3D|shape" "$W"/*.log; run gf $C
cat "$W"/*.log; ls -l "$W" | awk '{print $5, $9}'; grep -E "camera|inverse" "$W"/COD-Ultrawide-BO3-frame-1.csv | head; python -c "import sys;from PIL import Image;im=Image.open(sys.argv[1]);print('picture',im.size)" "$(cygpath -w "$W")/COD-Ultrawide-BO3-frame-1.bmp"
python -I test/read_hud.py "$(cygpath -w "$W")/COD-Ultrawide-BO3-frame-1.hud"
