# Builds the 32-bit faultrep.dll with the 64-bit MSYS2 mingw64 toolchain. No 32-bit libraries are needed.
param([string]$Out = (Join-Path $PSScriptRoot 'faultrep.dll'), [string]$Tools = 'C:\msys64\mingw64\bin')
$ErrorActionPreference = 'Stop'
$env:PATH = "$Tools;$env:PATH"
$work = Join-Path ([IO.Path]::GetTempPath()) ('bo2dll-' + [guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory $work | Out-Null
function Invoke-Tool { $tool, $rest = $args; & $tool @rest; if ($LASTEXITCODE) { throw "$tool failed" } }
Push-Location $PSScriptRoot
try {
    # Import libraries for only the Windows functions this file uses.
    $imports = @{
        kernel32 = 'CloseHandle@4 CreateFileA@28 CreateThread@24 DisableThreadLibraryCalls@4 GetCurrentProcess@0 GetCurrentProcessId@0 GetModuleFileNameA@12 GetModuleHandleA@4 GetProcAddress@8 GetSystemDirectoryA@8 GetTickCount@0 LoadLibraryA@4 ReadProcessMemory@20 Sleep@4 VirtualProtect@16 WriteFile@20 lstrcpyA@8'
        user32 = 'EnumWindows@8 GetClientRect@8 GetSystemMetrics@4 GetWindowLongA@8 GetWindowThreadProcessId@8 IsWindowVisible@4 wsprintfA wvsprintfA@12'
        winmm = 'timeBeginPeriod@4 timeEndPeriod@4'
    }
    $libs = foreach ($dll in $imports.Keys) {
        "LIBRARY $dll.dll`nEXPORTS`n" + ($imports[$dll] -replace ' ', "`n") | Set-Content "$work\$dll.def" -Encoding ascii
        Invoke-Tool dlltool -m i386 --as-flags=--32 -k -d "$work\$dll.def" -l "$work\lib$dll.a"
        "$work\lib$dll.a"
    }
    Invoke-Tool gcc -m32 -march=pentium4 -mfpmath=sse -Os -fno-strict-aliasing -Wall -Wextra -Werror -ffreestanding -fno-asynchronous-unwind-tables -fno-ident -c faultrep.c -o "$work\mod.o"
    Invoke-Tool windres -F pe-i386 version.rc "$work\version.o"
    Invoke-Tool ld -m i386pe -shared -s --kill-at --enable-stdcall-fixup --no-insert-timestamp --dynamicbase --nxcompat --no-seh `
        --major-subsystem-version 5 --minor-subsystem-version 1 --major-os-version 5 --minor-os-version 1 --subsystem windows `
        -e _DllEntry@12 "$work\mod.o" "$work\version.o" faultrep.def @libs -o $Out
} finally { Pop-Location; Remove-Item -Recurse -Force $work }
Get-FileHash -LiteralPath $Out | Select-Object Hash
