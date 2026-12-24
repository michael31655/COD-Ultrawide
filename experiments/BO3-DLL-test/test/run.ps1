# Builds the stand-in and runs all cases at the same time in hidden consoles.
# Usage: run.ps1 -Stock <original BlackOps3.exe> [-Work <folder>] [-Cases n,c,...] [-Brief]
# Case t waits two minutes and is not in the default list. Run it alongside with -Cases t and its own -Work folder.
param([Parameter(Mandatory)][string]$Stock, [string]$Work = (Join-Path ([IO.Path]::GetTempPath()) 'bo3-dll-standin'), [string]$Tools = 'C:\msys64\mingw64\bin', [string[]]$Cases = @('n', 'c', 'm', 'k', 'z', 'h', 'x', 'o'), [switch]$Brief)
$ErrorActionPreference = 'Stop'
$env:PATH = "$Tools;$env:PATH"
if ((Get-FileHash -LiteralPath $Stock).Hash -ne '51CA63BBC660E0826943C60DA67606F6BCB4B3B519528B5E0548C68C9423A323') { throw 'Not the original EXE.' }
function Invoke-Tool { $tool, $rest = $args; & $tool @rest; if ($LASTEXITCODE) { throw "$tool failed" } }
New-Item -ItemType Directory -Force $Work | Out-Null
$imports = @{
    kernel32 = 'ExitProcess GetCommandLineA GetModuleHandleA GetProcAddress GetStdHandle GetSystemDirectoryA GetTickCount Sleep VirtualProtect VirtualQuery WriteFile lstrcpyA'
    user32 = 'CreateWindowExA DefWindowProcA DestroyWindow DispatchMessageA PeekMessageA RegisterClassA ShowWindow wvsprintfA'
    hid = 'HidD_GetAttributes HidD_GetHidGuid HidP_GetCaps' # by name, as the game does
}
$libs = foreach ($dll in $imports.Keys) {
    "LIBRARY $dll.dll`nEXPORTS`n" + (($imports[$dll] -split ' ' | ForEach-Object { $_ -replace '@(\d+)', ' @$1 NONAME' }) -join "`n") | Set-Content "$Work\$dll.def" -Encoding ascii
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
# letter = case: n normal, m three copies and one read by code, k two read by code, z none, h two samples never change,
# c check only, x other version, o other program name, t too few samples change within two minutes
$runs = foreach ($v in $Cases) {
    $dir = "$Work\case-$v"; New-Item -ItemType Directory -Force $dir | Out-Null
    $exe = if ($v -eq 'o') { "$dir\other.exe" } else { "$dir\BlackOps3.exe" }
    $extra = @(); if ($v -eq 'x') { $extra = @('stamp') }
    Invoke-Tool python -I "$PSScriptRoot\make-standin.py" $Stock "$Work\code.bin" $symbol['Start'] $symbol['_import_start'] $symbol['_import_end'] $exe @extra
    # The installer writes the selected ratio after the tag. Do the same here.
    $mod = [IO.File]::ReadAllBytes("$PSScriptRoot\..\mod\hid.dll")
    $at = [Text.Encoding]::GetEncoding(28591).GetString($mod).IndexOf('COD-ULTRAWIDE-B3') + 20
    [BitConverter]::GetBytes([float]$(if ($v -eq 'c') { 1920 / 1080 } else { 5120 / 1440 })).CopyTo($mod, $at)
    [IO.File]::WriteAllBytes("$dir\hid.dll", $mod)
    Remove-Item "$dir\COD-Ultrawide-BO3.log" -ErrorAction SilentlyContinue
    $p = New-Object Diagnostics.ProcessStartInfo $exe, $(if ($v -eq 'o') { 'x' } else { $v })
    $p.UseShellExecute = $false; $p.CreateNoWindow = $true; $p.RedirectStandardOutput = $true; $p.WorkingDirectory = $dir
    $run = [Diagnostics.Process]::Start($p)
    [pscustomobject]@{ Case = $v; Dir = $dir; Run = $run; Text = $run.StandardOutput.ReadToEndAsync() }
}
foreach ($r in $runs) {
    if (!$r.Run.WaitForExit($(if ($r.Case -eq 't') { 150000 } else { 60000 }))) { $r.Run.Kill(); throw "Case '$($r.Case)' timed out" }
    "=== case '$($r.Case)' exit $($r.Run.ExitCode)"; if ($Brief -and !$r.Run.ExitCode) { ($r.Text.Result.Trim() -split "`r?`n")[-1] } else { $r.Text.Result }
    $log = "$($r.Dir)\COD-Ultrawide-BO3.log"
    if ($Brief) { } elseif (Test-Path -LiteralPath $log) { '--- log'; Get-Content -LiteralPath $log } else { '--- no log' }
    $expect = switch ($r.Case) {
        'n' { 'Selected ratio 3.555556', 'Changed samples 12 of 12', '16:9 values found: 1. Changing the one at 0x02F59230 now.', 'Changed and read back correctly.',
              'code references to 0x02F59230: 2 0x004F1001 0x01001003', 'Game window 5120 x 1440, ratio 3.555556', 'window size, whole numbers: 1', 'from 0x03252FF0: 0 0 0 0 5120 1440', 'window size, fractions: 1', 'from 0x1A252000: 6.000000 3.000000', '1280 x 720, fractions: 1', 'window ratio: 1' }
        'c' { '(check only)', 'Check only: the one at 0x02F59230 would be changed. Nothing was changed.' }
        'm' { 'More than one 16:9 value.', '16:9 values found: 3. Changing the one at 0x030A8104 now.' }
        'k' { '16:9 values found: 3. Nothing was changed.' }
        'z' { '16:9 values found: 0. Nothing was changed.' }
        'h' { 'Changed samples 10 of 12', 'Changed and read back correctly.' }
        'x' { 'different version. Nothing was changed.' }
        't' { 'Timed out', 'Nothing was changed.' }
    }
    foreach ($e in $expect) { if (!(Select-String -LiteralPath $log -SimpleMatch $e -Quiet)) { "FAIL  log lacks: $e"; $bad = $true } }
    if ($r.Run.ExitCode -or (Test-Path -LiteralPath $log) -eq ($r.Case -eq 'o')) { $bad = $true }
}
if ($bad) { throw 'Stand-in checks failed' }
'All stand-in cases passed'
