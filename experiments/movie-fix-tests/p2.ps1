param($id,$dir,$n,$mod)
$ErrorActionPreference='Stop'; $r='E:\Local AI Projects\MW2 patch'; $src="R:\SteamLibrary\steamapps\common\$dir"; $w=Join-Path $PSScriptRoot "t-$id"; Remove-Item $w -Recurse -Force -ErrorAction SilentlyContinue; [void](mkdir $w)
$tool="$id-Ultrawide-patcher.exe"; Copy-Item "$r\bin\$id\$tool" $w; $t="$w\$n"; $m="$w\$mod"
$a=[Reflection.Assembly]::LoadFrom("$w\$tool"); $g=$a.GetType('Game',$true); $f=[Reflection.BindingFlags]'NonPublic,Static'
function D { $g.GetMethod('Detect',$f).Invoke($null,$null) }
function Chg($x,$y){ $g.GetMethod('Change',$f).Invoke($null,[object[]]@([int]$x,[int]$y)) }
function P($k) { $g.GetProperty($k,$f).GetValue($null) }
function FH($x) { (Get-FileHash $x).Hash.Substring(0,12) }
function Ok($c,$d){ if(!$c){throw "FAIL $id $d"}; "PASS $id $d" }
$menu=$a.GetType('MenuWindow',$true); $z=[Reflection.BindingFlags]'NonPublic,Instance'
function Show($d) { $form=[Activator]::CreateInstance($menu,$true); $l=@(); foreach($k in 'apply','restore','message'){ $o=$menu.GetField($k,$z).GetValue($form); $l+= "[$($o.Text)$(if($k -ne 'message' -and !$o.Enabled){' (off)'})]" }; "$d $($l -join ' ')" }
$last=$g.GetField('Choices',$f).GetValue($null).Length-1
if($id -eq 'COD4'){
 Copy-Item "$src\$n.bak" $t; $orig=FH $t; Ok ((D) -eq -1) 'original recognised'; Show 'original:'
 Chg -1 $last; Ok ((D) -eq $last -and (P MoviesActive) -and (Test-Path $m)) "apply adds $mod"; Ok ((FH $t) -eq (FH "$src\$n")) 'EXE same as the confirmed patch'; Show 'patched:'
 Chg $last 0; Ok ((D) -eq 0 -and (P MoviesActive)) 'switch preset'
 Chg 0 -1; Ok ((D) -eq -1 -and (FH $t) -eq $orig -and !(Test-Path $m)) 'restore removes both'
 Copy-Item "$src\$n" $t -Force; Copy-Item "$src\$n.bak" "$t.bak" -Force; $i=D; Ok ($i -eq $last -and !(P MoviesActive)) 'installed older patch recognised'; Show 'older:'
 Chg $i $i; Ok ((D) -eq $last -and (P MoviesActive)) 'update adds the movie file'
 Copy-Item "$t.bak" $t -Force; [void](D); Show 'EXE reset by Steam:'; Chg -1 -1; Ok (!(Test-Path $m)) 'leftover removed'
 [IO.File]::WriteAllText($m,'other'); $x=$false; try{[void](D)}catch{$x=$true}; Ok ($x -and (Test-Path $m)) 'foreign ddraw.dll left alone'
} else {
 Copy-Item "$src\$n" $t; Ok ((D) -eq -1) 'original recognised'; Chg -1 $last; Ok ((D) -eq $last -and !(P Outdated)) 'install'; $new=FH $m; Show 'installed:'
 Copy-Item "$src\$mod" $m -Force; $i=D; Ok ($i -eq $last -and (P Outdated)) 'installed older mod recognised'; Show 'older:'
 Chg $i $i; Ok ((D) -eq $last -and !(P Outdated) -and (FH $m) -eq $new) 'update'; Chg $last -1; Ok ((D) -eq -1 -and !(Test-Path $m)) 'remove'
}
