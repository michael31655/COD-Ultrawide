# Tests profile.py on SYNTHETIC files: what it reads and what it refuses. Reading real games is separate, see README.md.
# Usage: profiler.ps1 -Work <folder prepared by prepare.ps1>
param([Parameter(Mandatory)][string]$Work)
$ErrorActionPreference = 'Stop'
[Diagnostics.Process]::GetCurrentProcess().PriorityClass = 'BelowNormal'
$stock = [IO.File]::ReadAllBytes("$Work\game\h1_sp64_ship.exe"); $first = "$Work\synthetic.rs"; $box = "$Work\profiler"
if (Test-Path $box) { Remove-Item $box -Recurse -Force }
$script:fail = 0; $script:count = 0
function Check($name, $ok) { $script:count++; if (!$ok) { $script:fail++ }; "{0}  {1}" -f $(if ($ok) { 'ok  ' } else { 'FAIL' }), $name }
# Writes a program, profiles it and returns the output. $script:wrote says whether a profile was saved.
function Profile-It($folder, [byte[]]$bytes, $name = 'h1_sp64_ship.exe', $build = 'SYNTHETIC') {
    New-Item -ItemType Directory -Force "$box\$folder" | Out-Null; [IO.File]::WriteAllBytes("$box\$folder\$name", $bytes)
    $out = "$box\profile.rs"; Remove-Item $out -ErrorAction SilentlyContinue
    $extra = @(); if ($build) { $extra = '--build', $build }
    $ErrorActionPreference = 'Continue'
    $text = (& cmd /c python -I "$PSScriptRoot\..\profile.py" "$box\$folder\$name" --write $out @extra '2>&1') -join "`n"
    $script:wrote = Test-Path $out; $text }
function Find-Section($name) { foreach ($i in 0..3) { $s = [BitConverter]::ToInt32($stock, 60) + 24 + 240 + 40 * $i; if ([Text.Encoding]::ASCII.GetString($stock, $s, 8).Trim("`0") -eq $name) { return $s } } }
$raw = [BitConverter]::ToInt32($stock, (Find-Section '.rdata') + 20); $code = [BitConverter]::ToInt32($stock, (Find-Section '.text') + 20)

$t = Profile-It plain $stock
Check 'a complete campaign EXE gives a profile' ($wrote -and $t -match 'hid.dll is imported by name only and is not in KnownDLLs' -and $t -match 'LAYOUT: readable .rdata with encrypted .text' -and [IO.File]::ReadAllText("$box\profile.rs").Contains('const TARGET_RVA: usize = 0x25_2230;'))
Check 'the same one every time' ((Get-FileHash "$box\profile.rs").Hash -eq (Get-FileHash $first).Hash)
Check 'the EXE is not changed' ((Get-FileHash "$box\plain\h1_sp64_ship.exe").Hash -eq (Get-FileHash "$Work\game\h1_sp64_ship.exe").Hash)
$t = Profile-It mp $stock 'h1_mp64_ship.exe'; Check 'multiplayer never gets a profile' (!$wrote -and $t -match 'only accepts h1_sp64_ship.exe')
$t = Profile-It build $stock 'h1_sp64_ship.exe' ''; Check 'an unknown Steam build is refused' (!$wrote -and $t -match 'Steam build is unknown')
$t = Profile-It zero (New-Object byte[] 100000); Check 'a file of zeros is refused' (!$wrote -and $t -match 'Not a program')
$b = $stock.Clone(); [Array]::Clear($b, $code + 0x20000, 0x30000); $t = Profile-It partial $b
Check 'a partly downloaded EXE is refused' (!$wrote -and $t -match 'large empty area')
$b = $stock.Clone(); $pattern = [Text.Encoding]::ASCII.GetBytes('readable program code '); for ($i = 0; $i -lt 0x200000; $i++) { $b[$code + $i] = $pattern[$i % 22] }
$t = Profile-It readable $b
Check 'readable code and data point to an EXE edit' (!$wrote -and $t -match 'An EXE edit may be simpler' -and $t -match 'both readable' -and $t -match 'Aligned 16:9 values in .rdata: 2\.')
$b = $stock.Clone(); [Array]::Copy($stock, $code, $b, $raw, 0x120000); $t = Profile-It hidden $b
Check 'encrypted data is refused, because the value cannot be found' (!$wrote -and $t -match '\.rdata is encrypted, so the value to change cannot be found')
$b = $stock.Clone(); [Array]::Clear($b, $raw + 0x51230, 4); $t = Profile-It none $b
Check 'no 64:27 value is refused' (!$wrote -and $t -match 'occurs 0 times')
$b = $stock.Clone(); [Array]::Copy($stock, $raw + 0x51230, $b, $raw + 0x60000, 4); $t = Profile-It two $b
Check 'two 64:27 values are refused' (!$wrote -and $t -match 'occurs 2 times')
$latin = [Text.Encoding]::GetEncoding(28591); $t = Profile-It nohid ($latin.GetBytes(($latin.GetString($stock) -creplace 'hid\.dll', 'foo.dll')))
Check 'without hid.dll there is no profile' (!$wrote -and $t -match 'does NOT fit as it is')
# A made-up Steam library, to check the install state without touching the real one.
$library = 'steamapps\common\Game'; New-Item -ItemType Directory -Force "$box\$library" | Out-Null
function Set-State($state) { "`"AppState`"`n{`n`t`"appid`"`t`t`"1`"`n`t`"name`"`t`t`"Synthetic`"`n`t`"StateFlags`"`t`t`"$state`"`n`t`"installdir`"`t`t`"Game`"`n`t`"buildid`"`t`t`"777`"`n}" | Set-Content "$box\steamapps\appmanifest_1.acf" -Encoding ascii }
Set-State 1026; $t = Profile-It $library $stock 'h1_sp64_ship.exe' ''; Check 'an unfinished Steam install is refused' (!$wrote -and $t -match 'was not opened' -and $t -notmatch 'SHA-256')
Set-State 4; $t = Profile-It $library $stock 'h1_sp64_ship.exe' ''; Check 'a finished one gives its build number' ($wrote -and [IO.File]::ReadAllText("$box\profile.rs").Contains('STEAM_BUILD: &str = "777"'))
$t = Profile-It 'steamapps\downloading\1' $stock; Check "Steam's download folder is refused" (!$wrote -and $t -match 'may be incomplete')
"SYNTHETIC profiler checks: $script:count, $script:fail failed"
exit [int]($script:fail -gt 0)
