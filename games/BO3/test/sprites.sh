# Checks the correction of flat fire, smoke and dust. No game files are used and no window is shown. "test/sprites.sh bin/clips" checks the private build.
set -e; cd "$(dirname "$0")/.."; export PATH="/c/msys64/mingw64/bin:$PATH"; W="${TEMP}/bo3sprites"; rm -rf "${W:?}"; mkdir -p "$W"
gcc -O2 -w test/sprites.c -o "$W/sprites.exe" -ldxgi -ldxguid -luser32 -lm; cp "${1:-bin}/d3d11.dll" "$W/"; cd "$W"; COD_UW_TEST_SOON=1 timeout 60 ./sprites.exe; grep -h -i "sprite\|deep" *.log; cd - >/dev/null
if ls "$W"/COD*recordings/*/deep-1.bin >/dev/null 2>&1; then python -I test/read_deep.py "$(cygpath -w "$W"/COD*recordings/*)" sprites; fi
