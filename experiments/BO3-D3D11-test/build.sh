# Builds bin/d3d11.dll with MSYS2's mingw64 gcc and Python.
set -e; cd "$(dirname "$0")"; export PATH="/c/msys64/mingw64/bin:$PATH"; mkdir -p bin/gen
python make.py bin/gen exports.txt
gcc -shared -O2 -Wall -Wno-misleading-indentation -static-libgcc -Ibin/gen layer.c bin/gen/stubs.s bin/gen/d3d11.def -o bin/d3d11.dll -ldxguid -luser32 -s
sha256sum bin/d3d11.dll
