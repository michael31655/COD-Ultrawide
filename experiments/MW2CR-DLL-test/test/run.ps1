# Runs the SYNTHETIC stand-in with the mod DLL, all chosen cases at the same time and without visible windows.
# Usage: run.ps1 -Work <folder prepared by prepare.ps1> [-Cases n,c,...] [-Brief]
#   n one 64:27 that code reads, in a 5120 x 1440 window     a the same at 3840 x 1080     b the same at 7680 x 2160
#   c as n, check only     u one that no code reads (two minutes)     z none     d two
#   w one at the wrong address      l read only by the code that unpacks last      h two samples never change
#   x other timestamp   i other image size   o other program name   p the launcher's name   e DLL without a profile
#   t code never unpacks (two minutes)
#   g the graphics part: resolution list, display scaling, black edges and saved frames     k the same, check only
# Two 16:9 values that code reads are present in every case and must never change.
param([Parameter(Mandatory)][string]$Work, [string[]]$Cases = @('n', 'a', 'b', 'c', 'u', 'z', 'd', 'w', 'l', 'h', 'x', 'i', 'o', 'p', 'e', 't', 'g', 'k'), [switch]$Brief)
$ErrorActionPreference = 'Stop'
[Diagnostics.Process]::GetCurrentProcess().PriorityClass = 'BelowNormal' # the stand-ins inherit it
$source = [IO.File]::ReadAllBytes("$Work\game\MW2CR.exe")
$pe = [BitConverter]::ToInt32($source, 60)
$A = '0x00252230'; $B = '0x00320FFC'; $16a = '0x00212994'; $16b = '0x002A0FFC'
$rdata = [BitConverter]::ToInt32($source, $pe + 24 + 240 + 40 + 20) # where .rdata is in the file
[byte[]]$limit = 0x26, 0xB4, 0x17, 0x40
function Get-Size($case) { switch ($case) { 'a' { 3840, 1080 } 'b' { 7680, 2160 } default { 5120, 1440 } } }
$runs = foreach ($v in $Cases) {
    $w, $h = Get-Size $v
    $dir = "$Work\case-$v"; New-Item -ItemType Directory -Force $dir | Out-Null
    $exe = "$dir\" + $(switch ($v) { 'o' { 'other.exe' } 'p' { 'MW2 Campaign Remastered Launcher.exe' } default { 'MW2CR.exe' } })
    $program = [byte[]]$source.Clone()
    if ($v -eq 'x') { $program[$pe + 8] = $program[$pe + 8] -bxor 1 }
    if ($v -eq 'i') { # one page larger, in the last section and in the header
        $last = $pe + 24 + 240 + 40 * 3 + 8
        [BitConverter]::GetBytes([BitConverter]::ToInt32($program, $last) + 4096).CopyTo($program, $last)
        [BitConverter]::GetBytes([BitConverter]::ToInt32($program, $pe + 80) + 4096).CopyTo($program, $pe + 80)
    }
    if ($v -in 'z', 'w') { [Array]::Clear($program, $rdata + 0x51230, 4) }
    if ($v -in 'd', 'w') { $limit.CopyTo($program, $rdata + 0x11FFFC) }
    [IO.File]::WriteAllBytes($exe, $program)
    # The installer writes the selected ratio after the tag. Do the same here.
    $mod = [IO.File]::ReadAllBytes("$Work\$(if ($v -eq 'e') { 'unprofiled' } else { 'synthetic' })\hid.dll")
    $at = [Text.Encoding]::GetEncoding(28591).GetString($mod).IndexOf('COD-ULTRAWIDE-H2') + 20
    if ($at -lt 20) { if ($v -ne 'e') { throw 'No settings tag in hid.dll.' } }
    else { [BitConverter]::GetBytes([float]$(if ($v -in 'c', 'k') { 2560 / 1080 } else { $w / $h })).CopyTo($mod, $at) }
    [IO.File]::WriteAllBytes("$dir\hid.dll", $mod)
    Remove-Item "$dir\*.log", "$dir\*.bmp" -ErrorAction SilentlyContinue
    $p = New-Object Diagnostics.ProcessStartInfo $exe, $v
    $p.UseShellExecute = $false; $p.CreateNoWindow = $true; $p.RedirectStandardOutput = $true; $p.WorkingDirectory = $dir
    $run = [Diagnostics.Process]::Start($p)
    [pscustomobject]@{ Case = $v; Dir = $dir; Run = $run; Text = $run.StandardOutput.ReadToEndAsync() }
}
$passed = 0; $failed = 0; $inner = 0; $innerFailed = 0
foreach ($r in $runs) {
    $bad = @()
    if (!$r.Run.WaitForExit($(if ($r.Case -in 't', 'u') { 170000 } elseif ($r.Case -in 'g', 'k') { 160000 } else { 60000 }))) { $r.Run.Kill(); $bad += 'timed out' }
    $text = $r.Text.Result
    if ($text -match '(\d+) checks, (\d+) failed') { $inner += [int]$Matches[1]; $innerFailed += [int]$Matches[2] } else { $bad += 'the stand-in did not finish' }
    if ($r.Run.ExitCode) { $bad += "exit code $($r.Run.ExitCode)" }
    $log = "$($r.Dir)\COD-Ultrawide-MW2CR.log"
    $idle = $r.Case -in 'o', 'p', 'e'
    $lines = if (Test-Path -LiteralPath $log) { [IO.File]::ReadAllText($log) } else { '' }
    if ($idle -and @(Get-ChildItem -LiteralPath $r.Dir -File).Count -ne 2) { $bad += 'a file was written although the mod must stay idle' }
    # Normal runs at every size and check only must log the same details.
    $w, $h = Get-Size $r.Case; $narrow = [Math]::Floor($h * 64 / 27)
    $details = 'Changed samples 12 of 12', '64:27 values found: 1, code references: 2.', "code references to ${A}: 2 0x00101001 0x00110FFE", "code references to ${16a}: 1 0x00102001", "code references to ${16b}: 1 0x00103001",
        "16:9 found 2: $16a $16b", "Game window $w x $h, ratio 3.555556", 'Same window, second look:', 'window size, whole numbers: 1', "from 0x00321FF0: 0 0 0 0 $w $h 0 0 0 0 3.555556",
        'window size, fractions: 1', 'from 0x01221000: 6.000000 3.000000', '1280 x 720, fractions: 1', 'in game data, window ratio: 1', 'in game data, 16:9: 0', 'in game data, 64:27: 1',
        'narrower picture, whole numbers: 1', "$narrow $h", 'narrower picture, fractions: 1'
    $scene = 'Picture buffer created 5120 x 1440, format 28, windowed 1', 'MEASURED PICTURE 3413 x 1440 in a frame of 5120 x 1440. Black at the left 853, right 854, top 0, bottom 0', 'MEASURED PICTURE 5120 x 1440 in a frame of 5120 x 1440. Black at the left 0, right 0', 'Picture buffer resized to 2560 x 1440, result 0x00000000', 'MEASURED PICTURE 2560 x 1440 in a frame of 2560 x 1440', 'Saved frame 1', '(F10)'
    $changed = "The one at $A is left alone. F9 switches it.", 'F9 pressed. Changed and read back correctly, now 3.555556', 'F9 pressed. Changed and read back correctly, now 2.370370'
    $expect = switch ($r.Case) {
        'n' { 'Selected ratio 3.555556', 'version SYNTHETIC', "64:27 found 1: $A"; $changed; $details }
        { $_ -in 'a', 'b' } { 'Selected ratio 3.555556', "64:27 found 1: $A"; $changed; $details }
        'c' { 'Selected ratio 2.370370 (check only)', "64:27 found 1: $A", "Check only: the one at $A would be changed. Nothing was changed."; $details }
        'g' { $changed; $scene; 'Desktop 7680 x 2160 was missing and is added'; 'Resolution list for format 28: Windows reports', 'Graphics objects ready: picture 1, outputs' }
        'k' { 'Display scaling: left alone.', 'Nothing was changed.'; $scene; 'Resolution list for format 28: Windows reports' }
        'u' { 'Timed out', 'Changed samples 12 of 12', '64:27 values found: 1, code references: 0. No code reads it. Nothing was changed.', "code references to ${16a}: 1" }
        'z' { '64:27 values found: 0, code references: 2. There must be exactly one. Nothing was changed.', "16:9 found 2: $16a $16b" }
        'd' { '64:27 values found: 2, code references: 2. There must be exactly one. Nothing was changed.', "code references to ${B}: 1", "16:9 found 2: $16a $16b" }
        'w' { '64:27 values found: 1, code references: 2. It is not at the expected address. Nothing was changed.', "64:27 found 1: $B", "code references to ${B}: 1" }
        'l' { 'Changed samples 12 of 12', "code references to ${A}: 1 0x001F1001"; $changed }
        'h' { 'Changed samples 10 of 12'; $changed }
        'x' { 'different version. Nothing was changed.' }
        'i' { 'different version. Nothing was changed.' }
        't' { 'Timed out', 'Changed samples 8 of 12', 'The code did not settle. Nothing was changed.' }
    }
    foreach ($e in $expect) { if (!$lines.Contains($e)) { $bad += "log lacks: $e" } }
    if ($r.Case -eq 'g' -and $lines -notmatch 'Display scaling: (turned off for this program|the program already handles it)') { $bad += 'display scaling was not handled' }
    if ($r.Case -in 'g', 'k') { # the first saved frame shows the scene with side bars, at a quarter of its size
        $f = "$($r.Dir)\COD-Ultrawide-MW2CR-frame-01.bmp"
        if (!(Test-Path $f)) { $bad += 'no saved frame' } else {
            Add-Type -AssemblyName System.Drawing; $p = New-Object Drawing.Bitmap $f
            $in = $p.GetPixel(640, 180); $side = $p.GetPixel(100, 180)
            if ($p.Width -ne 1280 -or $p.Height -ne 360 -or "$($in.R) $($in.G) $($in.B)" -ne '192 64 32' -or "$($side.R) $($side.G) $($side.B)" -ne '0 0 0') { $bad += "saved frame is wrong: $($p.Width) x $($p.Height), $in, $side" }
            $p.Dispose() } }
    if (($r.Case -in 'k', 'c', 'u', 'z', 'd', 'w', 'x', 'i', 't') -and $lines.Contains('Changed and read back')) { $bad += 'the log says something was changed' }
    if ($bad) { $failed++ } else { $passed++ }
    "$(if ($bad) { 'FAIL' } else { 'PASS' })  SYNTHETIC case $($r.Case)$(if ($bad) { ': ' + ($bad -join '; ') })"
    if (!$Brief -or $bad) { $text; if ($lines) { '--- log'; $lines } else { '--- no log' } }
}
"SYNTHETIC stand-in: $passed cases passed, $failed failed ($inner checks inside them, $innerFailed failed)"
exit [int]($failed + $innerFailed -gt 0)
