export PATH=/c/msys64/mingw64/bin:$PATH; cd "/e/Local AI Projects/MW2 patch/tests"
gcc -m32 -march=pentium4 -mfpmath=sse -Os -fno-strict-aliasing -Wall -Wextra -ffreestanding -fno-asynchronous-unwind-tables -mno-stack-arg-probe -I../shared -DMOVIE_GAP=${GAP:-11} -c movies.c -o $W/t.o && ld -m i386pe --enable-stdcall-fixup --subsystem console -e _start@0 $W/t.o $W/libk.a $W/libu.a -o $W/t.exe
cd "$SP"; rm -f *.yuv; C='R:/SteamLibrary/steamapps/common'
t(){ ./t.exe "#$C/$1/binkw32.dll|$C/$1/main/video/$2.bik|$3|$4|$W/$5.yuv"; echo; }
t "Call of Duty 4" killhouse_load 3556 150 a; t "Call of Duty 4" killhouse_load 2389 150 b; t "Call of Duty 4" killhouse_load 1778 150 c; t "Call of Duty 4" asad_speech_180 3556 20 d; t "Call of Duty 4" zakhaev_escape 3556 30 e
t "Call of Duty World at War" ber1_load 3556 150 w; t "Call of Duty World at War" ber1_load 1778 150 x
