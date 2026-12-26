# Builds the SYNTHETIC stand-in, profiles it with profile.py and builds the DLL and installer for it.
# Everything goes to $Work. Nothing here can be used with the real game. Run by all.ps1.
param([Parameter(Mandatory)][string]$Work, [string]$Tools = 'C:\msys64\mingw64\bin')
$ErrorActionPreference = 'Stop'
$env:PATH = "$Tools;$env:PATH"
function Invoke-Tool { $tool, $rest = $args; & $tool @rest; if ($LASTEXITCODE) { throw "$tool failed" } }
New-Item -ItemType Directory -Force $Work | Out-Null
$imports = @{
    kernel32 = 'ExitProcess GetCommandLineA GetModuleHandleA GetProcAddress GetStdHandle GetSystemDirectoryA GetTickCount Sleep VirtualAlloc VirtualProtect VirtualQuery WriteFile lstrcpyA'
    user32 = 'CreateWindowExA EnumDisplaySettingsA GetDesktopWindow GetSystemMetrics DefWindowProcA DestroyWindow DispatchMessageA PeekMessageA RegisterClassA ShowWindow wvsprintfA'
    dxgi = 'CreateDXGIFactory'
    d3d11 = 'D3D11CreateDevice'
    hid = 'HidD_GetAttributes HidD_GetHidGuid HidP_GetCaps' # by name, as Advanced Warfare does
}
$libs = foreach ($dll in $imports.Keys) {
    "LIBRARY $dll.dll`nEXPORTS`n" + ($imports[$dll] -replace ' ', "`n") | Set-Content "$Work\$dll.def" -Encoding ascii
    Invoke-Tool dlltool -d "$Work\$dll.def" -l "$Work\lib$dll.a"
    "$Work\lib$dll.a"
}
$names = objdump -p "$env:SystemRoot\System32\hid.dll" | Select-String '^\s*\[ *\d+\] \+base\[ *\d+\]\s+[0-9a-f]{4} (\w+)' | ForEach-Object { '"' + $_.Matches[0].Groups[1].Value + '\0"' }
if (!$names) { throw 'No hid.dll names found.' }
"#define NAMES $($names -join ' ')" | Set-Content "$Work\names.h" -Encoding ascii
Invoke-Tool gcc -include "$Work\names.h" -O1 -fno-strict-aliasing -fno-builtin -Wall -ffreestanding -mno-stack-arg-probe -fno-asynchronous-unwind-tables -c "$PSScriptRoot\standin.c" -o "$Work\standin.o"
Invoke-Tool ld -m i386pep --image-base 0x140000000 --file-alignment 512 -T "$PSScriptRoot\standin.ld" -e Start "$Work\standin.o" @libs -o "$Work\linked.exe"
Invoke-Tool objcopy -O binary -j .all "$Work\linked.exe" "$Work\code.bin"
$symbol = @{}; nm "$Work\linked.exe" | ForEach-Object { $p = $_ -split ' '; $symbol[$p[2]] = '0x' + $p[0] }
New-Item -ItemType Directory -Force "$Work\game" | Out-Null
$exe = "$Work\game\MW2CR.exe"
Invoke-Tool python -I "$PSScriptRoot\make-standin.py" "$Work\code.bin" $symbol['Start'] $symbol['_import_start'] $symbol['_import_end'] $exe
Invoke-Tool python -I "$PSScriptRoot\..\profile.py" $exe --write "$Work\synthetic.rs" --build SYNTHETIC | Set-Content "$Work\profile.txt"
# One DLL with the synthetic profile and one with an empty profile, both with their installer.
$empty = "$Work\empty.rs"
"const PROFILED: bool = false;`nconst GAME_VERSION: &str = `"`";`nconst EXE_SIZE: usize = 0;`nconst EXE_SHA256: &str = `"`";`nconst STAMP: u32 = 0;`nconst IMAGE: u32 = 0;`n" +
    ((('TEXT', 'RDATA', 'DATA', 'DATA_STORED') | ForEach-Object { "const ${_}: (usize, usize) = (0, 0);" }) -join "`n") + "`nconst TARGET: u32 = 0;`nconst TARGET_RVA: usize = 0;`nconst STORED: [(usize, [u32; 4]); 12] = [(0, [0; 4]); 12];" | Set-Content $empty -Encoding ascii
& "$PSScriptRoot\..\build.ps1" -GameProfile "$Work\synthetic.rs" -Out "$Work\synthetic"
& "$PSScriptRoot\..\build.ps1" -GameProfile $empty -Out "$Work\unprofiled"
