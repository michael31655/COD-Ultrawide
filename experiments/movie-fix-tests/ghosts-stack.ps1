param($src,$out)
$ErrorActionPreference='Stop'; $root=Split-Path (Split-Path $PSScriptRoot); $n='iw6sp64_ship.exe'; $stock="$src\$n.original-24723416.bak"
$w=Join-Path $out 'ghosts-stack'; Remove-Item $w -Recurse -Force -EA SilentlyContinue; [void](mkdir $w); $t="$w\$n"; $b="$t.bak"; $d="$w\hid.dll"
Copy-Item "$root\bin\Ghosts\Ghosts-Ultrawide-patcher.exe" $w
$a=[Reflection.Assembly]::LoadFrom("$w\Ghosts-Ultrawide-patcher.exe"); $g=$a.GetType('Game',$true); $f=[Reflection.BindingFlags]'NonPublic,Static'; $z=[Reflection.BindingFlags]'NonPublic,Instance'; $menu=$a.GetType('MenuWindow',$true)
function D { $g.GetMethod('Detect',$f).Invoke($null,$null) }
function Chg($x,$y){ [void](D); $g.GetMethod('Change',$f).Invoke($null,[object[]]@([int]$x,[int]$y)) }
function FHash($p){ (Get-FileHash $p).Hash }
function Ok($c,$m){ if(!$c){throw "FAIL $m"}; "PASS $m" }
function St($p){ [BitConverter]::ToUInt64([IO.File]::ReadAllBytes($p),0x1D0) }
function Buttons { $o=[Activator]::CreateInstance($menu,$true); $r="$($menu.GetField('apply',$z).GetValue($o).Text) $($menu.GetField('apply',$z).GetValue($o).Enabled) / $($menu.GetField('restore',$z).GetValue($o).Enabled) / $($menu.GetField('backupStatus',$z).GetValue($o).Text)"; $o.Dispose(); $r }
$orig=FHash $stock
Copy-Item $stock $t; Chg -1 4; $new=FHash $t; $x=[IO.File]::ReadAllBytes($stock); $y=[IO.File]::ReadAllBytes($t); $diff=@(for($i=0;$i -lt 4096;$i++){if($x[$i] -ne $y[$i]){$i}})
Ok ((St $t) -eq 2097152 -and (FHash $b) -eq $orig -and !($diff | ? {$_ -lt 0x1D0 -or $_ -ge 0x1D8})) "fresh install sets the stack, backup is the original. $(Buttons)"
Ok ($new -eq (FHash "$src\$n")) 'the result equals the EXE the player used for the whole campaign'
Chg 4 0; Ok ((D) -eq 0 -and (St $t) -eq 2097152) 'another ratio keeps the stack'
Chg 0 -1; Ok ((FHash $t) -eq $orig -and !(Test-Path $d)) 'restore gives the original'
Remove-Item "$w\*" -Exclude *patcher.exe -Force; Copy-Item "$src\$n",$stock,"$src\$n.bak","$src\hid.dll" $w; $bak=FHash $b
Ok ((D) -eq 4) "the player's EXE is recognised. $(Buttons)"
if((Buttons) -match '^Update patch True'){ Chg 4 4; 'the player has an older hid.dll, updated' }
Ok ((Buttons) -match '^Already applied False / True / Backup verified') 'nothing left to do, restore offered'
Chg 4 -1; Ok ((FHash $t) -eq $orig -and (FHash $b) -eq $bak) 'restore works from the backup that holds our edit, and leaves it alone'
Chg -1 4; Ok ((FHash $t) -eq $new) 'and patches again'
Copy-Item "$src\$n.bak" $t -Force; Remove-Item $b; Ok ((Buttons) -match '^Update patch True') "1.1 is offered the update. $(Buttons)"
Chg 4 4; Ok ((FHash $t) -eq $new) 'update gives the same file as a fresh install'
Remove-Item "$w\*" -Exclude *patcher.exe -Force; $y=[IO.File]::ReadAllBytes($stock); [BitConverter]::GetBytes([uint64]1048576).CopyTo($y,0x1D0); [IO.File]::WriteAllBytes($t,$y)
Ok ((D) -eq -1 -and (Buttons) -match 'Apply patch True / True') "stack set by hand. $(Buttons)"
Chg -1 4; Ok ((FHash $t) -eq $new -and (FHash $b) -eq $orig) 'installs, and the backup is the true original'
$y=[IO.File]::ReadAllBytes($t); $y[0x5000]=$y[0x5000] -bxor 1; [IO.File]::WriteAllBytes($t,$y); $r=$false; try{[void](D)}catch{$r=$true}; Ok $r 'one other changed byte is refused'
Copy-Item $stock $t -Force; $y=[IO.File]::ReadAllBytes($stock); $y[0x5000]=$y[0x5000] -bxor 1; [IO.File]::WriteAllBytes($b,$y); $r=$false; try{Chg -1 4}catch{$r=$true}; Ok ($r -and (FHash $t) -eq $orig) 'a damaged backup is refused'
