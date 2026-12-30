param([Parameter(Mandatory)][string]$Stock, [string]$Work = (Join-Path ([IO.Path]::GetTempPath()) 'bo1-sides-standin'), [string]$Tools = 'C:\msys64\mingw64\bin')
$ErrorActionPreference = 'Stop'
$env:PATH = "$Tools;$env:PATH"
if ((Get-FileHash $Stock).Hash -ne '5F7E83FA34090B0162C70EF8689452EAEE7F2225E83DF62703E9202EE3209549') { throw 'Not the original EXE.' }
function Invoke-Tool { $tool, $rest = $args; & $tool @rest; if ($LASTEXITCODE) { throw "$tool failed" } }
New-Item -ItemType Directory -Force $Work | Out-Null
$imports = @{
    kernel32 = 'ExitProcess@4 GetCommandLineA@0 GetStdHandle@4 GetTickCount@0 Sleep@4 WriteFile@20'
    user32 = 'wsprintfA wvsprintfA@12'
}
$libs = foreach ($dll in 'kernel32', 'user32', 'XINPUT1_3') {
    $body = if ($dll -eq 'XINPUT1_3') { "XInputGetState@8 @2 NONAME`nXInputSetState@8 @3 NONAME`nXInputGetCapabilities@12 @4 NONAME" } else { $imports[$dll] -replace ' ', "`n" }
    "LIBRARY $dll.dll`nEXPORTS`n$body" | Set-Content "$Work\$dll.def" -Encoding ascii
    Invoke-Tool dlltool -m i386 --as-flags=--32 -k -d "$Work\$dll.def" -l "$Work\lib$dll.a"
    "$Work\lib$dll.a"
}
Invoke-Tool gcc -m32 -march=pentium4 -mfpmath=sse -O1 -fno-strict-aliasing -fno-builtin -Wall -ffreestanding -fno-asynchronous-unwind-tables -c "$PSScriptRoot\sides.c" -o "$Work\sides.o"
Invoke-Tool ld -m i386pe --image-base 0x400000 --file-alignment 512 -T "$PSScriptRoot\standin.ld" -e _Start@0 "$Work\sides.o" @libs -o "$Work\linked.exe"
Invoke-Tool objcopy -O binary -j .all "$Work\linked.exe" "$Work\code.bin"
$symbol = @{}; nm "$Work\linked.exe" | ForEach-Object { $p = $_ -split ' '; $symbol[$p[2]] = '0x' + $p[0] }
$size = [Convert]::ToInt32($symbol['_import_end'], 16) - [Convert]::ToInt32($symbol['_import_start'], 16)
Invoke-Tool python -I "$PSScriptRoot\make-standin.py" $Stock "$Work\code.bin" $symbol['_Start@0'] $symbol['_import_start'] $size "$Work\standin.exe"
$library = [IO.File]::ReadAllBytes("$PSScriptRoot\..\ratio\xinput1_3.dll")
$at = [Text.Encoding]::GetEncoding(28591).GetString($library).IndexOf('COD-ULTRAWIDE-BO1') + 20
[BitConverter]::GetBytes([float](5120 / 1440)).CopyTo($library, $at)
[IO.File]::WriteAllBytes("$Work\XINPUT1_3.dll", $library)
Remove-Item "$Work\COD-Ultrawide-BO1.log" -ErrorAction SilentlyContinue
$p = New-Object Diagnostics.ProcessStartInfo "$Work\standin.exe"
$p.UseShellExecute = $false; $p.CreateNoWindow = $true; $p.RedirectStandardOutput = $true; $p.WorkingDirectory = $Work
$run = [Diagnostics.Process]::Start($p); $answer = $run.StandardOutput.ReadToEndAsync()
if (!$run.WaitForExit(60000)) { $run.Kill(); throw 'Stand-in timed out' }
$answer.Result
'--- log'; Get-Content "$Work\COD-Ultrawide-BO1.log" | Select-Object -First 12
if ($run.ExitCode) { throw 'Checks failed' }
