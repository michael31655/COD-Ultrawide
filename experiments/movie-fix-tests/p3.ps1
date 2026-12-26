$ErrorActionPreference='Stop'; $src='R:\SteamLibrary\steamapps\common\Call of Duty Black Ops'; $w="$PSScriptRoot\t-BO1"; Remove-Item $w -Recurse -Force -EA SilentlyContinue; [void](mkdir $w)
Copy-Item 'E:\Local AI Projects\MW2 patch\bin\BO1\BO1-Ultrawide-patcher.exe' $w; Copy-Item "$src\BlackOps.exe","$src\XINPUT1_3.dll" $w
$a=[Reflection.Assembly]::LoadFrom("$w\BO1-Ultrawide-patcher.exe"); $g=$a.GetType('Game',$true); $f=[Reflection.BindingFlags]'NonPublic,Static'; $z=[Reflection.BindingFlags]'NonPublic,Instance'; $menu=$a.GetType('MenuWindow',$true)
function Show($d){ $o=[Activator]::CreateInstance($menu,$true); "$d [$($menu.GetField('apply',$z).GetValue($o).Text)] $($menu.GetField('message',$z).GetValue($o).Text)" }
function D { $g.GetMethod('Detect',$f).Invoke($null,$null) }
$i=D; "preset $i outdated $($g.GetProperty('Outdated',$f).GetValue($null))"; Show 'installed today:'
$g.GetMethod('Change',$f).Invoke($null,[object[]]@([int]$i,[int]$i)); "after update: preset $(D) outdated $($g.GetProperty('Outdated',$f).GetValue($null))"; Show 'updated:'
$g.GetMethod('Change',$f).Invoke($null,[object[]]@([int]$i,-1)); "removed: $(D) file left $(Test-Path "$w\XINPUT1_3.dll") exe same $((Get-FileHash "$w\BlackOps.exe").Hash -eq (Get-FileHash "$src\BlackOps.exe").Hash)"
