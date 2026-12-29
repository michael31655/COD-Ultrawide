param([Parameter(Mandatory)][string]$Stock, [string]$Work = (Join-Path ([IO.Path]::GetTempPath()) 'bo2-dll-standin'), [string]$Tools = 'C:\msys64\mingw64\bin', [switch]$Timeout, [string]$ReShade, [string[]]$Only)
$ErrorActionPreference = 'Stop'
$env:PATH = "$Tools;$env:PATH"
if ((Get-FileHash $Stock).Hash -ne '6ECB35C2EBA856A63F70F2DB110A42F0BCCAF3B87A7A5FFF6AC39628321B9858') { throw 'Not the original EXE.' }
function Invoke-Tool { $tool, $rest = $args; & $tool @rest; if ($LASTEXITCODE) { throw "$tool failed" } }
New-Item -ItemType Directory -Force $Work | Out-Null
$imports = @{
    kernel32 = 'ExitProcess@4 GetCommandLineA@0 GetModuleHandleA@4 GetProcAddress@8 GetStdHandle@4 GetSystemDirectoryA@8 GetTickCount@0 LoadLibraryA@4 Sleep@4 VirtualQuery@12 WriteFile@20 lstrcpyA@8'
    user32 = 'CreateWindowExA@48 DefWindowProcA@16 DestroyWindow@4 DispatchMessageA@4 PeekMessageA@20 RegisterClassA@4 ShowWindow@8 wvsprintfA@12'
    faultrep = 'ReportFault@8'
}
$libs = foreach ($dll in $imports.Keys) {
    "LIBRARY $dll.dll`nEXPORTS`n$($imports[$dll] -replace ' ', "`n")" | Set-Content "$Work\$dll.def" -Encoding ascii
    Invoke-Tool dlltool -m i386 --as-flags=--32 -k -d "$Work\$dll.def" -l "$Work\lib$dll.a"
    "$Work\lib$dll.a"
}
Invoke-Tool gcc -m32 -march=pentium4 -mfpmath=sse -O1 -fno-strict-aliasing -fno-builtin -Wall -ffreestanding -fno-asynchronous-unwind-tables -c "$PSScriptRoot\standin.c" -o "$Work\standin.o"
Invoke-Tool ld -m i386pe --image-base 0x400000 --file-alignment 512 -T "$PSScriptRoot\standin.ld" -e _Start@0 "$Work\standin.o" @libs -o "$Work\linked.exe"
Invoke-Tool objcopy -O binary -j .all "$Work\linked.exe" "$Work\code.bin"
$symbol = @{}; nm "$Work\linked.exe" | ForEach-Object { $p = $_ -split ' '; $symbol[$p[2]] = '0x' + $p[0] }
$size = [Convert]::ToInt32($symbol['_import_end'], 16) - [Convert]::ToInt32($symbol['_import_start'], 16)
$cases = @('', '21x9', '16x9', 'stamp', 'ratio'); if ($Timeout) { $cases += 'timeout' }; if ($ReShade) { $cases += 'reshade' }; if ($Only) { $cases = $Only }
$runs = foreach ($v in $cases) {
    $dir = "$Work\case-$v"; New-Item -ItemType Directory -Force $dir | Out-Null
    $extra = @(); if ($v -in 'stamp', 'ratio') { $extra = @($v) }
    $letter = switch ($v) { '' { 'n' } 'reshade' { 'n' } '21x9' { 'u' } '16x9' { 's' } 'timeout' { 't' } default { 'x' } }
    Invoke-Tool python -I "$PSScriptRoot\make-standin.py" $Stock "$Work\code.bin" $symbol['_Start@0'] $symbol['_import_start'] $size "$dir\standin.exe" @extra
    $mod = [IO.File]::ReadAllBytes("$PSScriptRoot\..\mod\faultrep.dll")
    $at = [Text.Encoding]::GetEncoding(28591).GetString($mod).IndexOf('COD-ULTRAWIDE-BO2') + 20
    $ratio = switch ($v) { '21x9' { 3440 / 1440 } '16x9' { 16 / 9 } default { 5120 / 1440 } }
    [BitConverter]::GetBytes([float]$ratio).CopyTo($mod, $at)
    [IO.File]::WriteAllBytes("$dir\faultrep.dll", $mod)
    if ($v -eq 'reshade') { Copy-Item $ReShade "$dir\dxgi.dll" }
    Remove-Item "$dir\COD-Ultrawide-BO2.log" -ErrorAction SilentlyContinue
    $p = New-Object Diagnostics.ProcessStartInfo "$dir\standin.exe", $letter
    $p.UseShellExecute = $false; $p.CreateNoWindow = $true; $p.RedirectStandardOutput = $true; $p.WorkingDirectory = $dir
    $run = [Diagnostics.Process]::Start($p); $run.PriorityClass = 'BelowNormal'
    [pscustomobject]@{ Case = $v; Dir = $dir; Run = $run; Text = $run.StandardOutput.ReadToEndAsync() }
}
foreach ($r in $runs) {
    if (!$r.Run.WaitForExit($(if ($r.Case -eq 'timeout') { 140000 } else { 80000 }))) { $r.Run.Kill(); throw "Case '$($r.Case)' timed out" }
    "=== case '$($r.Case)' exit $($r.Run.ExitCode)"; $r.Text.Result
    $log = "$($r.Dir)\COD-Ultrawide-BO2.log"
    if (Test-Path $log) { '--- log'; Get-Content $log | ForEach-Object { if ($_.Length -gt 150) { $_.Substring(0, 150) + '...' } else { $_ } } } else { '--- no log' }
    $expect = switch ($r.Case) {
        '16x9' { 'Ratio set.', 'Game window 1920 x 1080,', 'Loading screen or movie opened.', 'Screen found', 'The game closed.' }
        { $_ -in '', '21x9', 'reshade' } { 'Screen found', 'The game made a new screen.', 'Black sides on (start screen).', 'Black sides on (movie).', 'visor after', 'skip line after', 'Credits found.', 'Ratio set.', 'Game window ', 'r_loadingScreen 0x02990000', 'Movie found.', 'Mission movie found.', 'title after', 'later', 'A mission title is open and was not recognised.', 'no movie was recognised.', 'The game closed.' }
        'ratio' { 'Nothing was changed.' }
        'timeout' { 'within two minutes. Nothing was changed.' }
    }
    foreach ($e in $expect) { if (!(Select-String -LiteralPath $log -SimpleMatch $e -Quiet)) { "FAIL  log lacks: $e"; $bad = $true } }
    if ($r.Run.ExitCode -or (Test-Path $log) -eq ($r.Case -eq 'stamp')) { $bad = $true }
}
if ($bad) { throw 'Stand-in checks failed' }
'All stand-in cases passed'
