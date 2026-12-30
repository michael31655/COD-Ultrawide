param([Parameter(Mandatory)][ValidateSet('COD2','COD4','WaW','MW2','BO1','MW3','Ghosts','AW','BO3')][string]$Game, [Parameter(Mandatory)][string]$Work, [string]$Bin, [string]$Common = 'R:\SteamLibrary\steamapps\common', [string]$Pictures)
$ErrorActionPreference = 'Stop'
. "$PSScriptRoot\window.ps1"
. "$PSScriptRoot\originals.ps1"
if (!$Bin) { $Bin = Join-Path (Split-Path $PSScriptRoot) 'bin' }
if (Test-Path -LiteralPath $Work) { throw 'Use a new work folder.' }
[void][IO.Directory]::CreateDirectory($Work); $Work = (Resolve-Path -LiteralPath $Work).ProviderPath
$script:count = 0; $script:fail = 0
function Check([string]$Name, $Ok) { $script:count++; if (!$Ok) { $script:fail++; "FAIL $Game $Name" } else { "PASS $Game $Name" } }
$installer = "$Work\$Game-Ultrawide-patcher.exe"; Copy-Item -LiteralPath "$Bin\$Game\$Game-Ultrawide-patcher.exe" -Destination $installer
$assembly = [Reflection.Assembly]::LoadFile($installer)
$assembly.GetType('Running').GetField('Named', $windowFlags).SetValue($null, [Func[string, bool]] { param($n) $false })
$mode = $assembly.GetType('WindowMode')
if ($mode) { $mode.GetField('Screen', $windowFlags).SetValue($null, [Func[string]] { '5120x1440' }) }
else {
    $g = $assembly.GetType('Game')
    $g.GetField('Screen', $windowFlags).SetValue($null, [Func[int[]]] { , [int[]](5120, 1440) })
    $g.GetField('testDesktop', $windowFlags).SetValue($null, [int[]](5120, 1440, 240))
}
$script:scaled = $false; $script:layer = $null; $script:layerFails = $false
$scaling = $assembly.GetType('Scaling')
$scaling.GetField('InUse', $windowFlags).SetValue($null, [Func[bool]] { $script:scaled })
$scaling.GetField('ReadLayer', $windowFlags).SetValue($null, [Func[string, string]] { param($e) if ((Split-Path $e) -ne $Work) { throw 'wrong exe' }; if ($null -eq $script:layer) { [NullString]::Value } else { $script:layer } })
$scaling.GetField('WriteLayer', $windowFlags).SetValue($null, [Action[string, string]] { param($e, $v) if ((Split-Path $e) -ne $Work) { throw 'wrong exe' }; if ($script:layerFails) { throw [IO.IOException]'the registry refused' }; $script:layer = if ($v) { $v } else { $null } })
if ($Game -in 'COD4', 'WaW') { $mode.GetField('Profiles', $windowFlags).SetValue($null, "$Work\players\profiles") }
foreach ($pair in $files[$Game]) { $p = $pair.Split('|'); Copy-Item -LiteralPath (Join-Path $Common $p[0]) -Destination (Join-Path $Work $p[1]) }
if ($Game -eq 'BO3') { [IO.File]::WriteAllText("$Work\BlackOps3.exe", 'stand-in') }
$configs = switch ($Game) {
    'COD2' { 'main\players\One\config.cfg', 'main\players\Two\config.cfg' }
    { $_ -in 'COD4', 'WaW' } { 'players\profiles\One\config.cfg', 'players\profiles\$$$\config.cfg' }
    { $_ -in 'MW2', 'BO1' } { , 'players\config.cfg' }
    'BO3' { , 'players\config.ini' }
    default { , 'players2\config.cfg' }
}
$configs = @($configs | ForEach-Object { "$Work\$_" })
$latin = [Text.Encoding]::GetEncoding(28591)
$off = @{ 'r_mode' = '1920x1080'; 'vid_xpos' = '3'; 'vid_ypos' = '22' }
$on = @{ 'r_mode' = '5120x1440'; 'vid_xpos' = '0'; 'vid_ypos' = '0' }
switch ($Game) {
    { $_ -in 'MW2', 'MW3', 'Ghosts' } { $off['r_displayMode'] = 'fullscreen'; $on['r_displayMode'] = 'windowed (no border)' }
    { $_ -in 'COD2', 'COD4', 'WaW', 'BO1' } { $off['r_fullscreen'] = '1'; $on['r_fullscreen'] = '0' }
    'AW' { $off = @{ 'r_mode' = '5120x1440'; 'r_fullscreen' = '1'; 'r_fullscreenWindow' = '0' }; $on = @{ 'r_mode' = '5120x1440'; 'r_fullscreen' = '1'; 'r_fullscreenWindow' = '1' } }
    'BO3' { $off = @{ 'FullScreenMode' = '1'; 'WindowSize' = '1920x1080' }; $on = @{ 'FullScreenMode' = '2'; 'WindowSize' = '5120x1440' } }
}
function Get-Text($Values) {
    if ($Game -eq 'BO3') { return "// 0 - Windowed, 1 - Fullscreen, 2 - Fullscreen Window`r`nFullScreenMode = `"$($Values.FullScreenMode)`" // 0 to 2`r`nWindowSize = `"$($Values.WindowSize)`" // any text`r`nFOV = `"120`" // 65 to 120`r`n" }
    "unbindall`nbind F1 `"say r_mode`"`nseta name `"Zo$([char]0xEB)`"`n" + ((@($Values.Keys | Sort-Object | ForEach-Object { "seta $_ `"$($Values[$_])`"" }) + @('seta r_aspectRatio "auto"', 'seta sensitivity "5"')) -join "`n") + "`n"
}
function Put($Text) { foreach ($c in $configs) { [void][IO.Directory]::CreateDirectory((Split-Path $c)); [IO.File]::WriteAllBytes($c, $latin.GetBytes($Text)) } }
function Same($Text) { !@($configs | Where-Object { $latin.GetString([IO.File]::ReadAllBytes($_)) -cne $Text }).Count }
function Holds($Values) { !@(foreach ($c in $configs) { $t = [IO.File]::ReadAllText($c); foreach ($k in $Values.Keys) { if ($t -notmatch "(?m)^(seta )?$k (= )?`"$([regex]::Escape($Values[$k]))`"") { "$k" } } }).Count }
function Part([string]$Name) { Get-Part $form $Name }
function Open { if ($script:form) { $script:form.Dispose() }; $script:form = New-InstallerWindow $assembly; [OffScreen]::Show($script:form) }
function Tick([bool]$On) { (Part borderless).Checked = $On }
function Apply { (Part apply).PerformClick() }
function Fits { $m = Part message; [Windows.Forms.TextRenderer]::MeasureText($m.Text, $m.Font, [Drawing.Size]::new($m.Width - $m.Padding.Horizontal, 0), 'WordBreak,NoPrefix').Height -le $m.Height }
function Picture([string]$Name) { if ($Pictures) { [void][IO.Directory]::CreateDirectory($Pictures); [OffScreen]::Save($form, "$Pictures\$Game-$Name.png") } }
function Busy([bool]$Yes) { $assembly.GetType('Running').GetField('Named', $windowFlags).SetValue($null, $(if ($Yes) { [Func[string, bool]] { param($n) $true } } else { [Func[string, bool]] { param($n) $false } })) }
function Pick([int]$At) { (Part list).SelectedIndex = $At }
function Fresh { Open; if ((Part restore).Enabled) { (Part restore).PerformClick() }; if (Test-Path $record) { Remove-Item $record }; Put $text; Open; if ($Game -ne 'BO3') { Pick ($all.Count - 1) } }
$record = "$Work\COD-Ultrawide-Borderless.txt"; $form = $null
$library = @{ COD2 = 'gfx_d3d_x86_s.dll'; COD4 = 'ddraw.dll'; WaW = 'faultrep.dll'; MW2 = 'iw4sp.exe'; BO1 = 'XINPUT1_3.dll'; MW3 = 'iw5sp.exe'; Ghosts = 'hid.dll'; AW = 'hid.dll'; BO3 = 'd3d11.dll' }[$Game]
$source = if ($files[$Game]) { [IO.File]::ReadAllBytes((Join-Path $Work $files[$Game][0].Split('|')[1])) }
$stock = if (Test-Path "$Work\$library") { (Get-FileHash "$Work\$library").Hash } else { 'none' }

if ($Game -ne 'COD2') {
    Open; Check "no settings file: the box is off and says why: $((Part borderless).Text)" (!(Part borderless).Enabled -and (Part borderless).Text -eq 'Borderless fullscreen (start the game once first)')
    Picture 'no-settings'
    Apply; Check 'the mod still installs without one' ((Part restore).Enabled -and !(Test-Path $record)); (Part restore).PerformClick()
}
$text = Get-Text $off; Put $text
Open
$list = Part list; $all = $assembly.GetType('Game').GetField('Choices', $windowFlags).GetValue($null)
if ($Game -ne 'BO3') { for ($i = 0; $i -lt $all.Count; $i++) { if ($all[$i].Width -eq 5120 -and $all[$i].Height -eq 1440 -or $Game -ne 'COD2' -and $all[$i].Family -eq '32:9') { $list.SelectedIndex = $i } } }
Check 'the box is there, not ticked, and can be ticked' ((Part borderless).Enabled -and !(Part borderless).Checked -and (Part borderless).Text -eq 'Borderless fullscreen')
Picture 'open'
Apply
Check "installing without it leaves the screen mode alone: $((Part message).Text)" ($(if ($Game -eq 'COD2') { Holds @{ r_fullscreen = '1'; vid_xpos = '3' } } else { Same $(if ($Game -eq 'AW') { $text } else { $text }) }) -and !(Test-Path $record))
$plain = (Get-FileHash "$Work\$library").Hash; $before = @($configs | ForEach-Object { $latin.GetString([IO.File]::ReadAllBytes($_)) })[0]
Open; Tick $true
Check "ticking offers [$((Part apply).Text)]" ((Part apply).Enabled -and (Part apply).Text -eq 'Set screen mode' -and (Same $before))
Apply
Check "ticked: $((Part message).Text)" ((Holds $on) -and (Part borderless).Checked -and !(Part apply).Enabled -and (Part message).Text -like '*orderless fullscreen*' -and (Fits))
Picture 'on'
Check 'the rest of the settings file is untouched' (!@($configs | Where-Object { $t = $latin.GetString([IO.File]::ReadAllBytes($_)); $t -notlike "*sensitivity ""5""*" -and $Game -ne 'BO3' -or $Game -ne 'BO3' -and !$t.Contains("Zo$([char]0xEB)") -or $Game -eq 'BO3' -and $t -ne (Get-Text $on) }).Count)
if ($mode) { Check 'the mod file itself is the same' ((Get-FileHash "$Work\$library").Hash -eq $plain -and (Test-Path $record)) }
else {
    $a = [IO.File]::ReadAllBytes("$Work\$library"); Check 'the window style in the file has no frame' ([BitConverter]::ToUInt32($a, 0x12B17) -eq 0x80000000L)
    if ((Get-FileHash "$Work\$library").Hash -eq $plain) { Check 'the file changed' $false }
}
Open; Check 'opened again: still ticked, nothing to do' ((Part borderless).Checked -and !(Part apply).Enabled)
if (Part fov) {
    $f = Part fov; $f.GetType().GetProperty('Value', $windowFlags).SetValue($f, 90, $null); Tick $false
    Check "with FOV as well: [$((Part apply).Text)]" ((Part apply).Text -eq 'Apply changes')
    Apply; Check "both are done: $((Part message).Text)" ((Part message).Text -like '*90*' -and !(Part borderless).Checked -and (Fits) -and $f.GetType().GetProperty('Value', $windowFlags).GetValue($f, $null) -eq 90)
    $f.GetType().GetProperty('Value', $windowFlags).SetValue($f, $f.GetType().GetField('stock', $windowFlags).GetValue($f), $null); Tick $true; Apply; Open
    Check 'and back on' ((Holds $on) -and (Part borderless).Checked)
}
Tick $false; Apply
Check "switched off: $((Part message).Text)" ($(if ($mode) { Same $text } else { Holds @{ r_fullscreen = '1'; r_mode = '5120x1440' } }) -and !(Part borderless).Checked -and !(Test-Path $record))
Tick $true; Apply; (Part restore).PerformClick()
Check "removed: the former settings are back: $((Part message).Text)" ((Same $text) -and !(Test-Path $record) -and !(Part restore).Enabled)
Check 'removed: the game file is as before' ($(if (Test-Path "$Work\$library") { (Get-FileHash "$Work\$library").Hash } else { 'none' }) -eq $stock)
Open; if ($Game -ne 'BO3' -and $Game -ne 'COD2') { (Part list).SelectedIndex = $all.Count - 1 }; Tick $true; Apply
Check "installed together: $((Part message).Text)" ((Holds $on) -and (Fits) -and (Part borderless).Checked -and (Part restore).Enabled)
if ($mode) {
    $own = $latin.GetString([IO.File]::ReadAllBytes($configs[0])).Replace('"5120x1440"', '"3440x1440"'); Put $own
    (Part restore).PerformClick(); Check 'a size the player changed later is kept' (Holds @{ $(if ($Game -eq 'BO3') { 'WindowSize' } else { 'r_mode' }) = '3440x1440' })
    if ($Game -in 'MW2', 'MW3', 'Ghosts', 'AW', 'BO3') {
        Put (Get-Text $on); Open; Check 'already borderless in the game: shown as ticked' ((Part borderless).Checked)
        Apply; Check 'installing then changes no setting' ((Same (Get-Text $on)) -and !(Test-Path $record))
        Tick $false; Apply; Check 'and it can be switched to fullscreen' (!(Same (Get-Text $on)) -and !(Part borderless).Checked)
        (Part restore).PerformClick(); Check 'removing puts that back too' (Same (Get-Text $on))
    } else { (Part restore).Enabled | Out-Null }
    Put $text; Open; Apply; (Get-Item -LiteralPath $configs[-1]).IsReadOnly = $true; Tick $true; Apply
    Check "read-only settings: $((Part message).Text)" ((Part message).Text -like '*read-only*' -and (Same $text) -and !(Test-Path $record)); (Get-Item -LiteralPath $configs[-1]).IsReadOnly = $false
    $lock = [IO.File]::Open($configs[-1], 'Open', 'Read', 'Read'); Tick $true; Apply; $lock.Dispose()
    Check "settings in use: $((Part message).Text)" ((Part message).Text -like 'Windows would not open*' -and (Same $text) -and !(Test-Path $record))
    [IO.File]::WriteAllText($record, 'other'); Tick $true; Apply; Check "damaged record: $((Part message).Text)" ((Part message).Text -like '*damaged*' -and (Same $text)); Remove-Item $record
    $assembly.GetType('Running').GetField('Named', $windowFlags).SetValue($null, [Func[string, bool]] { param($n) $true }); Tick $true; Apply
    Check "refused while the game runs: $((Part message).Text)" ((Part message).Text -like 'Close *' -and (Same $text) -and !(Test-Path $record))
    Busy $false
    $strips = $Game -in 'COD4', 'WaW', 'BO1'; $size = if ($Game -eq 'BO3') { 'WindowSize' } else { 'r_mode' }
    Fresh; if ($Game -ne 'BO3') { Pick 0 }; Apply; $configs | ForEach-Object { (Get-Item -LiteralPath $_).IsReadOnly = $true }; Open; (Part restore).PerformClick(); $gone = !(Part restore).Enabled
    $configs | ForEach-Object { (Get-Item -LiteralPath $_).IsReadOnly = $false }
    Check "never ticked, settings read-only: the mod can still be removed $((Part message).Text)" ($gone -and (Same $text))
    if ($Game -ne 'BO3') {
        Fresh; Tick $true; Apply; Pick 0; Apply; Open; Check 'another ratio: the option stays on' ((Part borderless).Checked -and (Holds $on) -and (Part list).SelectedIndex -eq 0)
        (Part restore).PerformClick(); Check 'and is given back' ((Same $text) -and !(Test-Path $record))
    }
    foreach ($state in $(if ($Game -in 'COD4', 'Ghosts') { 'part' }), 'gone', 'unknown' | Where-Object { $_ }) {
        Fresh; Tick $true; Apply; if (!(Holds $on)) { Check 'on' $false }
        $main = if ($Game -eq 'BO3') { "$Work\BlackOps3.exe" } else { Join-Path $Work $files[$Game][0].Split('|')[1] }
        if ($state -eq 'part' -or $Game -notin 'MW2', 'MW3') { Remove-Item "$Work\$library" }; if ($state -ne 'part' -and $Game -ne 'BO3') { [IO.File]::WriteAllBytes($main, $source) }
        if ($state -eq 'unknown') { if ($Game -eq 'BO3') { Remove-Item $main } else { [IO.File]::WriteAllText($main, 'from another version') } }
        Open; $said = (Part message).Text; $button = (Part restore).Text
        if ($state -eq 'gone') { Picture 'left' }
        Check "mod file $state, option on: [$button] $said" ((Part restore).Enabled -and (Fits) -and $button -eq $(if ($state -eq 'part') { 'Restore original' } else { 'Undo screen mode' }))
        Busy $true; (Part restore).PerformClick(); Check "refused while the game runs: $((Part message).Text)" ((Part message).Text -like 'Close *' -and (Holds $on) -and (Test-Path $record)); Busy $false
        (Part restore).PerformClick(); Check "given back: $((Part message).Text)" ((Same $text) -and !(Test-Path $record) -and !(Part restore).Enabled -and (Fits))
        if ($Game -eq 'BO3') { [IO.File]::WriteAllText($main, 'stand-in') } else { [IO.File]::WriteAllBytes($main, $source) }
    }
    Fresh; Tick $true; Apply; Remove-Item $record; Open; Check "record lost: ticked is $((Part borderless).Checked)" ((Part borderless).Checked -eq !$strips)
    if ($strips) { Tick $true; Apply }; Tick $false; Apply
    Check 'it can still be switched to fullscreen' ((Holds $(if ($strips) { @{ r_fullscreen = '1' } } elseif ($Game -eq 'BO3') { @{ FullScreenMode = '1' } } elseif ($Game -eq 'AW') { @{ r_fullscreen = '1'; r_fullscreenWindow = '0' } } else { @{ r_displayMode = 'fullscreen' } })) -and !(Part borderless).Checked)
    Fresh; Tick $true; Apply; $configs | ForEach-Object { Remove-Item -LiteralPath $_ }; Open
    Check "settings deleted while on: $((Part borderless).Text)" (!(Part borderless).Enabled -and !(Part borderless).Checked -and (Part restore).Enabled)
    Put $text; Open; (Part restore).PerformClick(); Check 'new settings of the game are left alone' ((Same $text) -and !(Test-Path $record))
    Fresh; Tick $true; Apply; Put ''; Open; (Part restore).PerformClick(); Check "settings emptied by a crash: the mod can be removed $((Part message).Text)" ((Same '') -and !(Test-Path $record) -and !(Part restore).Enabled)
    if ($Game -ne 'BO3') { Fresh; Tick $true; Apply; Put ''; Open; $was = (Part borderless).Checked; Tick $true; Apply; Check 'and it can be ticked again' (!$was -and (Holds $on)) }
    Fresh; Tick $true; Apply; $mode.GetField('Screen', $windowFlags).SetValue($null, [Func[string]] { '3440x1440' }); Open
    $still = (Part borderless).Checked; Tick $false; Apply; $back = Same $text; Tick $true; Apply; $next = Holds @{ $size = '3440x1440' }; (Part restore).PerformClick()
    Check 'another monitor: still on, off gives the former size, on again takes the new one' ($still -and $back -and $next -and (Same $text)); $mode.GetField('Screen', $windowFlags).SetValue($null, [Func[string]] { '5120x1440' })
    if ($configs.Count -gt 1) {
        Fresh; Tick $true; Apply; $third = "$Work\players\profiles\Three\config.cfg"; [void][IO.Directory]::CreateDirectory((Split-Path $third)); [IO.File]::WriteAllBytes($third, $latin.GetBytes($text)); $configs += $third
        Open; $was = (Part borderless).Checked; Tick $true; Apply; Check 'a new profile: not ticked, ticking sets all of them' (!$was -and (Holds $on))
        (Part restore).PerformClick(); Check 'and all are given back' (Same $text); $configs = $configs[0..1]; Remove-Item -LiteralPath (Split-Path $third) -Recurse
    }
    if ($Game -in 'MW2', 'MW3', 'Ghosts', 'AW') {
        $script:scaled = $true; $script:layer = $null; Fresh; Tick $true; Apply; $script:layer = $null; Open; $was = (Part borderless).Checked; Tick $true; Apply
        Check 'the game folder moved, so Windows has no scaling entry: not ticked, ticking sets it' (!$was -and $script:layer -eq '~ HIGHDPIAWARE' -and (Holds $on))
        (Part restore).PerformClick(); Check 'and that is given back' ((Same $text) -and !$script:layer)
        Fresh; $script:layerFails = $true; Tick $true; Apply; $script:layerFails = $false
        Check "Windows refuses the scaling entry: $((Part message).Text)" ((Part message).Text -like '*refused*' -and (Same $text) -and !$script:layer -and !(Test-Path $record)); $script:scaled = $false
    }
    Check 'no temporary files left' (!(Get-ChildItem $Work -Recurse -Filter *.tmp))
} else {
    (Part restore).PerformClick(); Open; (Part list).SelectedIndex = 0
    Check "another size: $((Part borderless).Text)" (!(Part borderless).Enabled -and (Part borderless).Text -like "*only at this screen's size*")
    Picture 'closed'
    $wide = @($all | ForEach-Object { "$($_.Width)x$($_.Height)" }).IndexOf('5120x1440')
    (Part list).SelectedIndex = $wide; Tick $true; Apply; $script:scaled = $true; $script:layer = $null; Open
    Check "the game folder moved, so Windows has no scaling entry: [$((Part apply).Text)]" ((Part apply).Enabled -and (Part apply).Text -eq 'Set resolution'); Apply
    Check 'and it is set again' ($script:layer -eq '~ HIGHDPIAWARE' -and (Holds $on)); $script:scaled = $false
    $modes = [int[][]]::new(1); $modes[0] = [int[]](1920, 1080, 60); $g.GetField('testModes', $windowFlags).SetValue($null, $modes); $g.GetField('testDesktop', $windowFlags).SetValue($null, [int[]](1920, 1080, 60))
    $g.GetField('Screen', $windowFlags).SetValue($null, [Func[int[]]] { , [int[]](1920, 1080) }); Open
    Check "a monitor without that size: [$((Part apply).Text)] $((Part borderless).Text)" (!(Part borderless).Enabled -and (Part apply).Text -eq 'Set screen mode'); Apply
    Check 'switching off sets fullscreen again and takes the scaling entry away' ((Holds @{ r_fullscreen = '1' }) -and !$script:layer)
    (Part restore).PerformClick(); Check "and all of it is given back: $((Part message).Text)" (Same $text)
    $g.GetField('testModes', $windowFlags).SetValue($null, $null); $g.GetField('testDesktop', $windowFlags).SetValue($null, [int[]](5120, 1440, 240)); $g.GetField('Screen', $windowFlags).SetValue($null, [Func[int[]]] { , [int[]](5120, 1440) })
}
$assembly.GetType('Running').GetField('Named', $windowFlags).SetValue($null, [Func[string, bool]] { param($n) $false })
if (Test-Path $record) { Remove-Item $record }; $script:scaled = $true; $uses = $Game -in 'COD2', 'MW2', 'MW3', 'Ghosts', 'AW'
foreach ($had in $null, '~ RUNASADMIN', '~ HIGHDPIAWARE') {
    $script:layer = $had; Open; if ((Part restore).Enabled) { (Part restore).PerformClick() }; Put $text; Open
    if ($Game -eq 'COD2') { (Part list).SelectedIndex = @($all | ForEach-Object { "$($_.Width)x$($_.Height)" }).IndexOf('5120x1440') }
    Tick $true; if (Part fov) { $f = Part fov; $f.GetType().GetProperty('Value', $windowFlags).SetValue($f, 91, $null) }; Apply
    $want = if (!$uses) { $had } elseif (!$had) { '~ HIGHDPIAWARE' } elseif ($had -like '*HIGHDPI*') { $had } else { "$had HIGHDPIAWARE" }
    Check "display scaling with [$had]: [$($script:layer)] $((Part message).Text)" ($script:layer -eq $want -and (Holds $on) -and (Fits) -and ((Part message).Text -like '*scaling is now off*') -eq ($want -ne $had))
    Tick $false; Apply; $given = $script:layer -eq $had; Tick $true; Apply; (Part restore).PerformClick()
    Check "and it is given back when switched off and when removed" ($given -and $script:layer -eq $had -and !(Test-Path $record))
}
foreach ($s in 1, 1.25, 1.5, 2) {
    Set-WindowScale $form $s; $box = Part borderless; $label = Part listTitle
    $wide = [Windows.Forms.TextRenderer]::MeasureText($box.Text, $box.Font, [Drawing.Size]::new(9999, 99), 'NoPadding,NoPrefix,SingleLine').Width + 30 * $s
    Check "at $([int]($s * 100))% the box fits and touches nothing" ($wide -le $box.Width -and !$box.Bounds.IntersectsWith($label.Bounds) -and $label.Left + [Windows.Forms.TextRenderer]::MeasureText($label.Text, $label.Font).Width -le $box.Left)
}
$form.Dispose()
"$($script:count) checks, $($script:fail) failed"
if ($script:fail) { exit 1 }
