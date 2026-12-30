#!/bin/bash
export PATH=/c/msys64/mingw64/bin:$PATH; H="$(cd "$(dirname "$0")" && pwd)"; cd "$1" || exit 1
run(){ cp "$1" lock-data.bin; gcc -m32 -march=pentium4 -mfpmath=sse -Os -fno-strict-aliasing -Wall -ffreestanding -fno-asynchronous-unwind-tables -mno-stack-arg-probe "-DWHERE=$2" -DSTART=$3 $4 -I"$H/../../games/BO1/ratio" -I"$H/../../shared" -c "$H/lock.c" -o lock.o && ld -m i386pe --enable-stdcall-fixup --subsystem console -e _start@0 lock.o libk2.a libu.a -o lock.exe && ./lock.exe; }
F='{"0x74b82","0x75059","0x75295","0x753fa","0x75725"}'; P='{"0xfc316","0xfc7e7","0xfca23","0xfcb88","0xfcea6"}'
echo "== frontend"; run bo1.bin "$F" 0x74b00; echo "== patch"; run bo1p.bin "$P" 0xfc300; echo "== not in the list"; run bo1p.bin "$P" 0xfc300 -DHIDDEN
