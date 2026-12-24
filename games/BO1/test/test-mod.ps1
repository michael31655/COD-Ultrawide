# Builds and runs the stand-in in a hidden console. Usage: test-mod.ps1 -Stock <original BlackOps.exe> [-Work <folder>]
param([Parameter(Mandatory)][string]$Stock, [string]$Work = (Join-Path ([IO.Path]::GetTempPath()) 'bo1-dll-standin'), [string]$Tools = 'C:\msys64\mingw64\bin')
$ErrorActionPreference = 'Stop'
$env:PATH = "$Tools;$env:PATH"
if ((Get-FileHash $Stock).Hash -ne '5F7E83FA34090B0162C70EF8689452EAEE7F2225E83DF62703E9202EE3209549') { throw 'Not the original EXE.' }
function Invoke-Tool { $tool, $rest = $args; & $tool @rest; if ($LASTEXITCODE) { throw "$tool failed" } }
New-Item -ItemType Directory -Force $Work | Out-Null
$imports = @{
    kernel32 = 'CreateThread@24 ExitProcess@4 GetCommandLineA@0 GetModuleFileNameA@12 GetModuleHandleA@4 GetProcAddress@8 GetStdHandle@4 GetSystemDirectoryA@8 LoadLibraryA@4 Sleep@4 VirtualQuery@12 WaitForSingleObject@8 WriteFile@20 lstrcatA@8'
    user32 = 'wsprintfA wvsprintfA@12'
    XINPUT1_3 = 'XInputGetState@8=XInputGetState@8 @2 NONAME XInputSetState@8=XInputSetState@8 @3 NONAME XInputGetCapabilities@12=XInputGetCapabilities@12 @4 NONAME'
}
$libs = foreach ($dll in $imports.Keys) {
    $body = if ($dll -eq 'XINPUT1_3') { "XInputGetState@8 @2 NONAME`nXInputSetState@8 @3 NONAME`nXInputGetCapabilities@12 @4 NONAME" } else { $imports[$dll] -replace ' ', "`n" }
    "LIBRARY $dll.dll`nEXPORTS`n$body" | Set-Content "$Work\$dll.def" -Encoding ascii
    Invoke-Tool dlltool -m i386 --as-flags=--32 -k -d "$Work\$dll.def" -l "$Work\lib$dll.a"
    "$Work\lib$dll.a"
}
Invoke-Tool gcc -m32 -march=pentium4 -mfpmath=sse -O1 -fno-strict-aliasing -fno-builtin -Wall -ffreestanding -fno-asynchronous-unwind-tables -c "$PSScriptRoot\standin.c" -o "$Work\standin.o"
Invoke-Tool ld -m i386pe --image-base 0x400000 --file-alignment 512 -T "$PSScriptRoot\standin.ld" -e _Start@0 "$Work\standin.o" @libs -Map "$Work\standin.map" -o "$Work\linked.exe"
Invoke-Tool objcopy -O binary -j .all "$Work\linked.exe" "$Work\code.bin"
$symbol = @{}; nm "$Work\linked.exe" | ForEach-Object { $p = $_ -split ' '; $symbol[$p[2]] = '0x' + $p[0] }
$all = @{}
foreach ($v in '', 'stamp', 'ratio', 'wait') {
    $dir = "$Work\case-$v"; New-Item -ItemType Directory -Force $dir | Out-Null
    $size = [Convert]::ToInt32($symbol['_import_end'], 16) - [Convert]::ToInt32($symbol['_import_start'], 16)
    $extra = @(); if ($v) { $extra = @($v) }
    $letter = switch ($v) { '' { 'n' } 'wait' { 'w' } default { 'x' } }
    Invoke-Tool python -I "$PSScriptRoot\make-standin.py" $Stock "$Work\code.bin" $symbol['_Start@0'] $symbol['_import_start'] $size "$dir\standin.exe" @extra
    # The installer writes the selected ratio after the tag. Do the same here.
    $mod = [IO.File]::ReadAllBytes("$PSScriptRoot\..\ratio\xinput1_3.dll")
    $at = [Text.Encoding]::GetEncoding(28591).GetString($mod).IndexOf("COD-ULTRAWIDE-BO1") + 20
    [BitConverter]::GetBytes([float](5120 / 1440)).CopyTo($mod, $at)
    [IO.File]::WriteAllBytes("$dir\XINPUT1_3.dll", $mod)
    Remove-Item "$dir\COD-Ultrawide-BO1.log" -ErrorAction SilentlyContinue
    $p = New-Object Diagnostics.ProcessStartInfo "$dir\standin.exe", $letter
    $p.UseShellExecute = $false; $p.CreateNoWindow = $true; $p.RedirectStandardOutput = $true; $p.WorkingDirectory = $dir
    $run = [Diagnostics.Process]::Start($p); $text = $run.StandardOutput.ReadToEndAsync()
    if (!$run.WaitForExit(60000)) { $run.Kill(); throw 'Stand-in timed out' }
    "=== case '$v' exit $($run.ExitCode)"; $text.Result
    if (Test-Path "$dir\COD-Ultrawide-BO1.log") { '--- log'; Get-Content "$dir\COD-Ultrawide-BO1.log" | Select-Object -First 12; '...'; Get-Content "$dir\COD-Ultrawide-BO1.log" -Tail 3 } else { '--- no log' }
    if ($run.ExitCode) { $bad = $true }
}
if ($bad) { throw 'Stand-in checks failed' }
