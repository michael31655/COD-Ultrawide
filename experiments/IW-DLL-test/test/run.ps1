# Builds the stand-in and runs all cases at the same time in hidden consoles.
# Usage: run.ps1 -Stock <original iw7_ship.exe> [-Work <folder>]
param([Parameter(Mandatory)][string]$Stock, [string]$Work = (Join-Path ([IO.Path]::GetTempPath()) 'iw-dll-standin'), [string]$Tools = 'C:\msys64\mingw64\bin')
$ErrorActionPreference = 'Stop'
$env:PATH = "$Tools;$env:PATH"
if ((Get-FileHash -LiteralPath $Stock).Hash -ne 'A883EE28EE9F552C63D8ED1E352F60501B2E256D8857CA178C6DD3AAE622723B') { throw 'Not the original EXE.' }
function Invoke-Tool { $tool, $rest = $args; & $tool @rest; if ($LASTEXITCODE) { throw "$tool failed" } }
New-Item -ItemType Directory -Force $Work | Out-Null
$imports = @{
    kernel32 = 'ExitProcess QueryPerformanceCounter QueryPerformanceFrequency GetCommandLineA GetModuleHandleA GetProcAddress GetStdHandle GetSystemDirectoryA GetTickCount Sleep VirtualProtect VirtualQuery WriteFile lstrcpyA'
    user32 = 'CreateWindowExA GetDesktopWindow DefWindowProcA DestroyWindow DispatchMessageA PeekMessageA RegisterClassA ShowWindow wvsprintfA'
    dsound = 'DirectSoundCaptureCreate@6 DirectSoundCreate8@11' # by number only, as the game does
}
$libs = foreach ($dll in $imports.Keys) {
    "LIBRARY $dll.dll`nEXPORTS`n" + (($imports[$dll] -split ' ' | ForEach-Object { $_ -replace '@(\d+)', ' @$1 NONAME' }) -join "`n") | Set-Content "$Work\$dll.def" -Encoding ascii
    Invoke-Tool dlltool -d "$Work\$dll.def" -l "$Work\lib$dll.a"
    "$Work\lib$dll.a"
}
Invoke-Tool gcc -O1 -fno-strict-aliasing -fno-builtin -Wall -ffreestanding -mno-stack-arg-probe -fno-asynchronous-unwind-tables -c "$PSScriptRoot\standin.c" -o "$Work\standin.o"
Invoke-Tool ld -m i386pep --image-base 0x140000000 --file-alignment 512 -T "$PSScriptRoot\standin.ld" -e Start "$Work\standin.o" @libs -o "$Work\linked.exe"
Invoke-Tool objcopy -O binary -j .all "$Work\linked.exe" "$Work\code.bin"
$symbol = @{}; nm "$Work\linked.exe" | ForEach-Object { $p = $_ -split ' '; $symbol[$p[2]] = '0x' + $p[0] }
# letter = case: n normal, r the game overwrites its layouts on every frame, u 21:9, w 16:9, x other version, o other program name
$cases = 'n', 'r', 'u', 'w', 'x', 'o'
$runs = foreach ($v in $cases) {
    $dir = "$Work\case-$v"; New-Item -ItemType Directory -Force $dir | Out-Null
    $exe = if ($v -eq 'o') { "$dir\other.exe" } else { "$dir\iw7_ship.exe" }
    $extra = @(); if ($v -eq 'x') { $extra = @('stamp') }
    Invoke-Tool python -I "$PSScriptRoot\make-standin.py" $Stock "$Work\code.bin" $symbol['Start'] $symbol['_import_start'] $symbol['_import_end'] $exe @extra
    # The installer writes the selected ratio after the tag. Do the same here.
    $mod = [IO.File]::ReadAllBytes("$PSScriptRoot\..\mod\dsound.dll")
    $at = [Text.Encoding]::GetEncoding(28591).GetString($mod).IndexOf('COD-ULTRAWIDE-IW') + 20
    [BitConverter]::GetBytes([float](5120 / 1440)).CopyTo($mod, $at)
    [IO.File]::WriteAllBytes("$dir\dsound.dll", $mod)
    Remove-Item "$dir\COD-Ultrawide-IW.log" -ErrorAction SilentlyContinue
    $p = New-Object Diagnostics.ProcessStartInfo $exe, $(if ($v -eq 'o') { 'x' } else { $v })
    $p.UseShellExecute = $false; $p.CreateNoWindow = $true; $p.RedirectStandardOutput = $true; $p.WorkingDirectory = $dir
    $run = [Diagnostics.Process]::Start($p)
    [pscustomobject]@{ Case = $v; Dir = $dir; Run = $run; Text = $run.StandardOutput.ReadToEndAsync() }
}
foreach ($r in $runs) {
    if (!$r.Run.WaitForExit(60000)) { $r.Run.Kill(); throw "Case '$($r.Case)' timed out" }
    "=== case '$($r.Case)' exit $($r.Run.ExitCode)"; $r.Text.Result
    $log = "$($r.Dir)\COD-Ultrawide-IW.log"
    if (Test-Path -LiteralPath $log) { '--- log'; Get-Content -LiteralPath $log } else { '--- no log' }
    $expect = switch ($r.Case) {
        'n' { 'Selected ratio 3.555556', 'Corrected 10 numbers. Horizontal scale was 6.000000 and 6.000000, now 3.000000 and 3.000000', 'F9 pressed. Correction off, numbers changed 10',
              'F9 pressed. Correction on, numbers changed 10', 'Game window 5120 x 1440', 'layout 0: 3.000000 3.000000 8.000000 3.000000 0.333333 0.333333 0 0 5120.000000 1440.000000 0 0 1706.666' }
        'r' { 'The game overwrites its layouts', 'The game stopped overwriting its layouts.' }
        'u' { 'Horizontal scale was 4.031250 and 4.031250, now 3.000000 and 3.000000' }
        'w' { 'Waiting for its screen layouts.' }
        'x' { 'different version. Nothing was changed.' }
    }
    foreach ($e in $expect) { if (!(Select-String -LiteralPath $log -SimpleMatch $e -Quiet)) { "FAIL  log lacks: $e"; $bad = $true } }
    if ($r.Run.ExitCode -or (Test-Path -LiteralPath $log) -eq ($r.Case -eq 'o')) { $bad = $true }
}
if ($bad) { throw 'Stand-in checks failed' }
'All stand-in cases passed'
