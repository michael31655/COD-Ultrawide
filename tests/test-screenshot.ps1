param([string]$Game = 'R:\SteamLibrary\steamapps\common\Call of Duty 4\iw3mp.exe', [string]$Work = (Join-Path ([IO.Path]::GetTempPath()) 'cod4-screenshot'), [string]$Tools = 'C:\msys64\mingw64\bin')
$ErrorActionPreference = 'Stop'
$env:PATH = "$Tools;$env:PATH"
function Invoke-Tool { $tool, $rest = $args; & $tool @rest; if ($LASTEXITCODE) { throw "$tool failed" } }
New-Item -ItemType Directory -Force $Work | Out-Null
$imports = @{
    kernel32 = 'CloseHandle@4 CopyFileA@12 CreateFileA@28 CreateThread@24 ExitProcess@4 GetCommandLineA@0 GetModuleHandleA@4 GetProcAddress@8 GetProcessHeap@0 GetStdHandle@4 GetSystemInfo@4 GetTickCount@0 HeapAlloc@12 HeapFree@12 ReadFile@20 SetFilePointer@16 Sleep@4 VirtualAlloc@16 VirtualFree@12 VirtualProtect@16 VirtualQuery@12 WriteFile@20'
    user32 = 'wsprintfA wvsprintfA@12'
}
$libs = foreach ($dll in $imports.Keys) {
    "LIBRARY $dll.dll`nEXPORTS`n" + ($imports[$dll] -replace ' ', "`n") | Set-Content "$Work\$dll.def" -Encoding ascii
    Invoke-Tool dlltool -m i386 --as-flags=--32 -k -d "$Work\$dll.def" -l "$Work\lib$dll.a"
    "$Work\lib$dll.a"
}
Invoke-Tool gcc -m32 -march=pentium4 -mfpmath=sse -O1 -fno-strict-aliasing -fno-builtin -Wall -Wno-unused-function -ffreestanding -fno-asynchronous-unwind-tables -c "$PSScriptRoot\screenshot.c" -o "$Work\screenshot.o"
$bad = $false
Invoke-Tool gcc -m32 -march=pentium4 -mfpmath=sse -O1 -fno-strict-aliasing -fno-builtin -Wall -ffreestanding -fno-asynchronous-unwind-tables -I "$PSScriptRoot\..\shared" -c "$PSScriptRoot\memory.c" -o "$Work\memory.o"
Invoke-Tool ld -m i386pe -e _start@0 "$Work\memory.o" @libs -o "$Work\memory.exe"
& "$Work\memory.exe" | Out-Host; if ($LASTEXITCODE) { $bad = $true }
foreach ($large in $true, $false) {
    $mark = if ($large) { '--large-address-aware' } else { '--disable-large-address-aware' }
    Invoke-Tool ld -m i386pe --image-base 0x400000 --section-start=.game=0x401000 --section-start=.text=0xE000000 --disable-dynamicbase $mark -e _start@0 "$Work\screenshot.o" @libs -o "$Work\screenshot.exe"
    foreach ($mode in 'a', 'b', 'd') {
        $p = New-Object Diagnostics.ProcessStartInfo "$Work\screenshot.exe", "|$mode $Game"
        $p.UseShellExecute = $false; $p.CreateNoWindow = $true; $p.RedirectStandardOutput = $true; $p.WorkingDirectory = $Work
        $run = [Diagnostics.Process]::Start($p); $text = $run.StandardOutput.ReadToEndAsync()
        if (!$run.WaitForExit(60000)) { $run.Kill(); throw 'Timed out' }
        "=== large addresses $large, case $mode, exit $($run.ExitCode)"; $text.Result
        if ($run.ExitCode) { $bad = $true }
    }
}
if ($bad) { throw 'Screenshot checks failed' }
