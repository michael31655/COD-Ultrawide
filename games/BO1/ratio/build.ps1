param([string]$Out, [string]$Tools = 'C:\msys64\mingw64\bin')
$ErrorActionPreference = 'Stop'
if (!$Out) { $Out = Join-Path $PSScriptRoot 'xinput1_3.dll' }
$env:PATH = "$Tools;$env:PATH"
$work = Join-Path ([IO.Path]::GetTempPath()) ('bo1dll-' + [guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory $work | Out-Null
function Invoke-Tool { $tool, $rest = $args; & $tool @rest; if ($LASTEXITCODE) { throw "$tool failed" } }
Push-Location $PSScriptRoot
try {
    $imports = @{
        kernel32 = 'CloseHandle@4 CreateFileA@28 CreateThread@24 DisableThreadLibraryCalls@4 GetCurrentProcess@0 GetCurrentProcessId@0 GetFileAttributesA@4 GetModuleFileNameA@12 GetModuleHandleA@4 GetProcAddress@8 GetSystemDirectoryA@8 GetTickCount@0 LoadLibraryA@4 Sleep@4 ReadProcessMemory@20 VirtualProtect@16 VirtualQuery@12 WriteFile@20 lstrcmpA@8 lstrcpyA@8 lstrlenA@4'
        user32 = 'EnumWindows@8 GetClientRect@8 GetMonitorInfoA@8 GetWindowLongA@8 GetWindowThreadProcessId@8 IsWindowVisible@4 MonitorFromWindow@8 SetWindowLongA@12 SetWindowPos@28 wsprintfA wvsprintfA@12'
    }
    $libs = foreach ($dll in $imports.Keys) {
        "LIBRARY $dll.dll`nEXPORTS`n" + ($imports[$dll] -replace ' ', "`n") | Set-Content "$work\$dll.def" -Encoding ascii
        Invoke-Tool dlltool -m i386 --as-flags=--32 -k -d "$work\$dll.def" -l "$work\lib$dll.a"
        "$work\lib$dll.a"
    }
    Invoke-Tool gcc -m32 -march=pentium4 -mfpmath=sse -Os -fno-strict-aliasing -Wall -Wextra -Werror -ffreestanding -fno-asynchronous-unwind-tables -fno-ident -c xinput1_3.c -o "$work\mod.o"
    Invoke-Tool windres -F pe-i386 version.rc "$work\version.o"
    Invoke-Tool ld -m i386pe -shared -s --kill-at --enable-stdcall-fixup --no-insert-timestamp --dynamicbase --nxcompat --no-seh `
        --major-subsystem-version 5 --minor-subsystem-version 1 --major-os-version 5 --minor-os-version 1 --subsystem windows `
        -e _DllMain@12 "$work\mod.o" "$work\version.o" xinput1_3.def @libs -o $Out
} finally { Pop-Location; Remove-Item -Recurse -Force $work }
Get-FileHash -LiteralPath $Out | Select-Object Hash
