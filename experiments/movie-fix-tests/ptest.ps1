param($id,$exe,$tool,$old,$out)
$ErrorActionPreference='Stop'; $w=Join-Path $out ("t-$id"); Remove-Item $w -Recurse -Force -ErrorAction SilentlyContinue; [void](mkdir $w)
$n=Split-Path $exe -Leaf; $t="$w\$n"; Copy-Item $tool $w; Copy-Item "$exe.bak" $t
$a=[Reflection.Assembly]::LoadFrom((Join-Path $w (Split-Path $tool -Leaf))); $g=$a.GetType('Game',$true); $f=[Reflection.BindingFlags]'NonPublic,Static'
function D { $g.GetMethod('Detect',$f).Invoke($null,$null) }
function Chg($x,$y){ $g.GetMethod('Change',$f).Invoke($null,[object[]]@([int]$x,[int]$y)) }
function M { $g.GetProperty('MoviesActive',$f).GetValue($null) }
function FHash { (Get-FileHash $t).Hash.Substring(0,12) }
$last=$g.GetField('Choices',$f).GetValue($null).Length-1; $orig=FHash
function Ok($c,$d){ if(!$c){throw "FAIL $id $d"}; "PASS $id $d" }
Ok ((D) -eq -1 -and !(M)) 'original recognised'
Chg -1 $last; $new=FHash; Ok ((D) -eq $last -and (M)) "apply gives $new"
Chg $last 0; Ok ((D) -eq 0 -and (M)) 'switch preset'
Chg 0 -1; Ok ((FHash) -eq $orig -and (D) -eq -1 -and !(M)) 'restore gives original'
Copy-Item $exe $t -Force; $i=D; Ok ($i -eq $last -and !(M)) "installed older patch recognised, preset $i"
Chg $i $i; Ok ((FHash) -eq $new -and (M)) 'update gives the same file as a fresh patch'
if($id -eq 'MW3'){ $h=$g.GetProperty('HudActive',$f); Ok $h.GetValue($null) 'HUD fix included'
  $full=@{}; Chg $i -1; $stk=[IO.File]::ReadAllBytes($t); for($k=0;$k -le $last;$k++){ [void](D); Chg (D) $k; $full[$k]=[IO.File]::ReadAllBytes($t); [void](D) }
  for($k=0;$k -le $last;$k++){ foreach($m in 'ratio only','with HUD','with movies'){ $x=$stk.Clone(); foreach($q in 0x1BCEF3,0x1BCFDC){ [Array]::Copy($full[$k],$q,$x,$q,4) }
    if($m -eq 'with HUD'){ [Array]::Copy($full[$k],0x8CF0F,$x,0x8CF0F,4) }; if($m -eq 'with movies'){ [Array]::Copy($full[$k],0x1A0AFB,$x,0x1A0AFB,0x148) }
    [IO.File]::WriteAllBytes($t,$x); $d=D; $need=!$h.GetValue($null) -or !(M); Chg $d $d; $u=FHash; [void](D); Chg $k -1; $rs=FHash; [IO.File]::WriteAllBytes($t,$full[$k]); Ok ($d -eq $k -and $need -and $u -eq (FHash) -and $rs -eq $orig) "older $m, preset $k" } }
  Copy-Item $exe $t -Force; $i=D; Chg $i $i }
$b=[IO.File]::ReadAllBytes($t); $o=if($id -eq 'MW2'){0xAF0E+4}else{0x1A0C32+3}; $b[$o]=$b[$o] -bxor 1; [IO.File]::WriteAllBytes($t,$b); $r=$false; try{[void](D)}catch{$r=$true}; Ok $r 'damaged edit refused'
Copy-Item $exe $t -Force; [void](D); Chg $i $i
$menu=$a.GetType('MenuWindow',$true); $form=[Activator]::CreateInstance($menu,$true); $z=[Reflection.BindingFlags]'NonPublic,Instance'
$ap=$menu.GetField('apply',$z).GetValue($form); $ms=$menu.GetField('message',$z).GetValue($form); "updated: [$($ap.Text)] $($ms.Text)"
Copy-Item $exe $t -Force; $form2=[Activator]::CreateInstance($menu,$true); $ap=$menu.GetField('apply',$z).GetValue($form2); $ms=$menu.GetField('message',$z).GetValue($form2); "older: [$($ap.Text)] $($ms.Text)"
