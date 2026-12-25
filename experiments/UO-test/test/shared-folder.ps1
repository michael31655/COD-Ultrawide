# Uses the installers of both games in one folder, in both orders. Usage: shared-folder.ps1 -Stock <folder with the
# original uo_*.dll> -StockCod1 <folder with the original cgamex86.dll and uix86.dll> -Work <empty scratch folder>
param([Parameter(Mandatory)][string]$Stock, [Parameter(Mandatory)][string]$StockCod1, [Parameter(Mandatory)][string]$Work)
$ErrorActionPreference = 'Stop'
if (Test-Path $Work) { Remove-Item $Work -Recurse -Force }; New-Item -ItemType Directory $Work | Out-Null
$own = 'uo_cgamex86.dll', 'uo_uix86.dll'; $other = 'cgamex86.dll', 'uix86.dll'
Copy-Item "$Stock\uo_cgamex86.dll", "$Stock\uo_uix86.dll", "$StockCod1\cgamex86.dll", "$StockCod1\uix86.dll", "$PSScriptRoot\..\bin\UO-test-installer.exe", "$PSScriptRoot\..\..\COD1-test\bin\COD1-test-installer.exe" $Work
$flags = [Reflection.BindingFlags]'NonPublic,Static,Public'
$UO = [Reflection.Assembly]::LoadFile("$Work\UO-test-installer.exe").GetType('Game'); $C1 = [Reflection.Assembly]::LoadFile("$Work\COD1-test-installer.exe").GetType('Game')
function Detect($g) { $g.GetMethod('Detect', $flags).Invoke($null, @()) }
function Change($g, $to) { $from = Detect $g; $g.GetMethod('Change', $flags).Invoke($null, @([int]$from, [int]$to)) | Out-Null }
function Hashes($names) { ($names | ForEach-Object { (Get-FileHash "$Work\$_").Hash }) -join ',' }
$script:n = 0; $script:bad = 0
function Check($name, $ok) { $script:n++; if (!$ok) { $script:bad++ }; "{0}  {1}" -f $(if ($ok) { 'ok  ' } else { 'FAIL' }), $name }
$a = Hashes $own; $b = Hashes $other
Change $UO 8; Check 'UO installed: COD1 files unchanged, COD1 not installed' ((Hashes $other) -eq $b -and (Detect $C1) -eq -1 -and (Detect $UO) -eq 8); $ua = Hashes $own
Change $C1 8; Check 'COD1 installed on top: UO files unchanged' ((Hashes $own) -eq $ua -and (Detect $UO) -eq 8 -and (Detect $C1) -eq 8); $cb = Hashes $other
Change $UO -1; Check 'UO removed: original, COD1 still installed' ((Hashes $own) -eq $a -and (Hashes $other) -eq $cb -and (Detect $C1) -eq 8)
Change $UO 3; Change $C1 -1; Check 'COD1 removed: original, UO still installed' ((Hashes $other) -eq $b -and (Detect $UO) -eq 3)
Change $C1 2; Check 'different presets side by side' ((Detect $UO) -eq 3 -and (Detect $C1) -eq 2)
Change $UO -1; Change $C1 -1; Check 'both removed: all four files original' ((Hashes $own) -eq $a -and (Hashes $other) -eq $b)
"$script:n checks, $script:bad failed"; if ($script:bad) { exit 1 }
