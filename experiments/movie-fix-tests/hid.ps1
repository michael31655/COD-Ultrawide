param($id,$src,$old,$out)
$ErrorActionPreference='Stop'; $w=Join-Path $out ("h-$id"); Remove-Item $w -Recurse -Force -EA SilentlyContinue; [void](mkdir $w)
$root=Split-Path (Split-Path $PSScriptRoot); $n=if($id -eq 'AW'){'s1_sp64_ship.exe'}else{'iw6sp64_ship.exe'}; $t="$w\$n"; $d="$w\hid.dll"
$stock=if($id -eq 'AW'){"$src\$n"}else{"$src\$n.original-24723416.bak"}; Copy-Item $stock $t; Copy-Item "$root\bin\$id\$id-Ultrawide-patcher.exe" $w
$a=[Reflection.Assembly]::LoadFrom("$w\$id-Ultrawide-patcher.exe"); $g=$a.GetType('Game',$true); $f=[Reflection.BindingFlags]'NonPublic,Static'; $z=[Reflection.BindingFlags]'NonPublic,Instance'; $menu=$a.GetType('MenuWindow',$true)
function D { $g.GetMethod('Detect',$f).Invoke($null,$null) }
function Chg($x,$y){ $g.GetMethod('Change',$f).Invoke($null,[object[]]@([int]$x,[int]$y)) }
function FH($p){ if(Test-Path $p){ (Get-FileHash $p).Hash.Substring(0,8) } else { 'none' } }
function Ok($c,$m){ if(!$c){throw "FAIL $id $m"}; "PASS $id $m" }
function Show($m){ $o=[Activator]::CreateInstance($menu,$true); $p=$menu.GetField('apply',$z).GetValue($o); $r=$menu.GetField('restore',$z).GetValue($o); "$m [$($p.Text) $($p.Enabled)] [$($r.Text) $($r.Enabled)] $($menu.GetField('message',$z).GetValue($o).Text)" }
function Ratio { $b=[IO.File]::ReadAllBytes($d); $s=[Text.Encoding]::GetEncoding(28591).GetString($b); $tag=if($id -eq 'AW'){"COD-ULTRAWIDE-AW`0`0`0`0"}else{"COD-ULTRAWIDE-GHOSTS-MOVIES`0"}; [BitConverter]::ToSingle($b,$s.IndexOf($tag,[StringComparison]::Ordinal)+$tag.Length) }
$orig=FH $t; $last=$g.GetField('Choices',$f).GetValue($null).Length-1
Ok ((D) -eq -1) 'original recognised'; Show '  original:'
Chg -1 $last; $exe=FH $t; $dll=FH $d; Ok ((D) -eq $last -and [math]::Abs((Ratio)-32/9) -lt 1e-5) "apply, exe $exe, hid.dll $dll"; Show '  applied:'
Chg $last 0; Ok ((D) -eq 0 -and [math]::Abs((Ratio)-64/27) -lt 0.02) "switch preset, ratio $(Ratio)"
Chg 0 -1; Ok ((D) -eq -1 -and (FH $t) -eq $orig -and !(Test-Path $d)) 'restore removes everything'
if($id -eq 'AW'){ Copy-Item $old $d } else { Copy-Item "$src\$n" $t -Force }
$i=D; Ok ($i -eq $last) "installed older version recognised, preset $i"; Show '  older:'
Chg $i $i; Ok ((D) -eq $last -and (FH $t) -eq $exe -and (FH $d) -eq $dll) 'update gives the same files as a fresh one'
Chg $last -1; [IO.File]::WriteAllText($d,'other mod'); $r=$false; try{[void](D)}catch{$r="$($_.Exception.InnerException.Message)"}; Ok ($r -match 'Another mod') 'foreign hid.dll refused'; Ok ([IO.File]::ReadAllText($d) -eq 'other mod') 'and left alone'
if($id -eq 'Ghosts'){ Remove-Item $d; [void](D); Chg -1 $last; Copy-Item $stock $t -Force; $o=D; Show '  EXE reset by Steam:'; Chg $o $last; Ok ((D) -eq $last -and (FH $t) -eq $exe) 'reapply after Steam reset' }
