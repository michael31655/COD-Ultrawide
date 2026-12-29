# Builds bin/d3d11.dll with MSYS2's mingw64 gcc and Python. "build.sh recorder" makes the build that records single frames, "build.sh clips" the one that records clips. Never release those two.
set -e; cd "$(dirname "$0")"; export PATH="/c/msys64/mingw64/bin:$PATH"; mkdir -p bin/gen
python make.py bin/gen exports.txt
gcc -shared -O2 -Wall -Wno-misleading-indentation -static-libgcc $([ "$1" = recorder ] && echo -DRECORDER) $([ "$1" = clips ] && echo -DCLIPS) -Ibin/gen layer.c bin/gen/stubs.s bin/gen/d3d11.def -o bin/d3d11.dll -ldxguid -luser32 -s
sha256sum bin/d3d11.dll
