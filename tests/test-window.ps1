param([Parameter(Mandatory)][string]$Game, [string]$Old, [string]$Common = 'R:\SteamLibrary\steamapps\common', [Parameter(Mandatory)][string]$Work)
$ErrorActionPreference = 'Stop'
. "$PSScriptRoot\window.ps1"
. "$PSScriptRoot\originals.ps1"
. "$PSScriptRoot\list.ps1"
$root = Split-Path $PSScriptRoot
$slider = $Game -notin 'BO2', 'BO3', 'IW'
$own = if ($Game -in 'COD1', 'UO', 'COD2') { 80 } else { 65 }
$names = @{ COD1 = 'Call of Duty'; UO = 'United Offensive'; COD2 = 'Call of Duty 2'; COD4 = 'Call of Duty 4'; WaW = 'World at War'; MW2 = 'Modern Warfare 2'; BO1 = 'Black Ops'; MW3 = 'Modern Warfare 3'; BO2 = 'Black Ops II'; Ghosts = 'Ghosts'; AW = 'Advanced Warfare'; BO3 = 'Black Ops III'; IW = 'Infinite Warfare' }
$kept = @{ COD2 = 'gfx_d3d_x86_s.dll'; COD4 = 'ddraw.dll'; WaW = 'faultrep.dll'; BO1 = 'XINPUT1_3.dll'; Ghosts = 'hid.dll'; AW = 'hid.dll'; MW2 = 'iw4sp.exe'; MW3 = 'iw5sp.exe' }
if (Test-Path -LiteralPath $Work) { throw 'Use a new work folder.' }
[void][IO.Directory]::CreateDirectory($Work)
$script:count = 0; $script:fail = 0
function Check([string]$Name, $Ok) { $script:count++; if (!$Ok) { $script:fail++; "FAIL $Game $Name" } else { "PASS $Game $Name" } }
$free = [Func[string, bool]] { param($n) $false }
function Open-Installer([string]$File = "$root\bin\$Game\$Game-Ultrawide-patcher.exe") {
    $copy = Join-Path $Work $(if ($File -eq $Old) { 'old.exe' } elseif ($script:made) { 'again.exe' } else { Split-Path $File -Leaf }); Copy-Item -LiteralPath $file -Destination $copy -Force
    $script:made = $made = [Reflection.Assembly]::LoadFile($copy)
    $settings = $made.GetType('Settings'); if ($settings -and $settings.GetField('ScalingInUse', $windowFlags)) { $settings.GetField('ScalingInUse', $windowFlags).SetValue($null, [Func[bool]] { $false }) }
    $scaling = $made.GetType('Scaling'); if ($scaling) { $scaling.GetField('InUse', $windowFlags).SetValue($null, [Func[bool]] { $false }) }
    $mode = $made.GetType('WindowMode'); if ($mode -and $mode.GetField('Profiles', $windowFlags)) { $mode.GetField('Profiles', $windowFlags).SetValue($null, "$Work\profiles") }
    $made.GetType('Running').GetField('Named', $windowFlags).SetValue($null, $free)
    return $made
}
$assembly = Open-Installer
function Get-Window { $f = New-InstallerWindow $assembly; [OffScreen]::Show($f); return $f }
function Get-Fov { (Get-Part $form fov).GetType().GetProperty('Value', $windowFlags).GetValue((Get-Part $form fov), $null) }
function Set-Fov([int]$Value) { (Get-Part $form fov).GetType().GetProperty('Value', $windowFlags).SetValue((Get-Part $form fov), $Value, $null) }
function Send-Key([string]$Key) { $f = Get-Part $form fov; [void]$f.GetType().GetMethod('OnKeyDown', $windowFlags).Invoke($f, @([Windows.Forms.KeyEventArgs]::new([Windows.Forms.Keys]$Key))) }
function Get-Tree { (Get-ChildItem -LiteralPath $Work -Recurse -File | Where-Object { $_.Name -notlike '*-Ultrawide-*.exe' } | Sort-Object FullName | ForEach-Object { $_.FullName.Substring($Work.Length) + ' ' + (Get-FileHash -LiteralPath $_.FullName).Hash }) -join "`n" }
function Get-Fits([double]$Scale) {
    Set-WindowScale $form $Scale; $bad = @(); $side = [int][Math]::Round(32 * $Scale)
    $shown = @($form.Controls | Where-Object { $_.Visible })
    foreach ($c in $shown) {
        if ($c.Left -lt $side - 2 * $Scale -or $c.Right -gt $form.ClientSize.Width - $side + 4 * $Scale + 1 -or $c.Bottom -gt $form.ClientSize.Height) { $bad += "outside $($c.GetType().Name) $($c.Text)" }
        $wide = [Windows.Forms.TextRenderer]::MeasureText($c.Text, $c.Font, [Drawing.Size]::new(99999, 999), 'NoPadding,NoPrefix,SingleLine').Width
        if ($c.GetType().Name -in 'ActionButton', 'InfoLabel' -and $wide -gt $c.Width - $c.Padding.Horizontal) { $bad += "too wide $($c.Text)" }
        if ($c.GetType().Name -eq 'TextLabel' -and $c -ne (Get-Part $form message) -and $wide -gt $c.Width) { $bad += "too wide $($c.Text)" }
    }
    $m = Get-Part $form message
    if ([Windows.Forms.TextRenderer]::MeasureText($m.Text, $m.Font, [Drawing.Size]::new($m.Width - $m.Padding.Horizontal, 0), 'WordBreak,NoPrefix').Height -gt $m.Height) { $bad += "too tall $($m.Text)" }
    for ($i = 0; $i -lt $shown.Count; $i++) { for ($k = $i + 1; $k -lt $shown.Count; $k++) { if ($shown[$i].Bounds.IntersectsWith($shown[$k].Bounds)) { $bad += "overlap $($shown[$i].Text) / $($shown[$k].Text)" } } }
    return $bad
}
$script:sizes = @{}
function Test-Look([string]$State) {
    foreach ($s in 1, 1.25, 1.5, 2) {
        $bad = @(Get-Fits $s); Check "$State at $([int]($s * 100))%: nothing cut off or overlapping $($bad -join '; ')" ($bad.Count -eq 0)
        if (!$script:sizes[$s]) { $script:sizes[$s] = "$($form.ClientSize)" } elseif ($script:sizes[$s] -ne "$($form.ClientSize)") { Check "$State keeps the window size" $false }
    }
    $words = (@($form.Text) + @($form.Controls | ForEach-Object { $_.Text })) -join ' '
    Check "$State has none of the dropped words" ($words -notmatch 'multiplayer|zombies|\bban|experimental|activision|unofficial|campaign')
    Check "$State shows either the status or a message" ((Get-Part $form message).Visible -ne (Get-Part $form backupStatus).Visible -and (Get-Part $form message).Visible -eq ((Get-Part $form message).Text -ne ''))
}
function Click([string]$Part) { (Get-Part $form $Part).PerformClick() }
$form = Get-Window
Test-Look 'wrong folder'
Check 'wrong folder: both buttons off, the text names this file' (!(Get-Part $form apply).Enabled -and !(Get-Part $form restore).Enabled -and ((Get-Part $form message).Text -like "Put $Game-Ultrawide-*" -or $Game -eq 'MW3'))
$form.Dispose()
foreach ($pair in $files[$Game]) { $p = $pair.Split('|'); Copy-Item -LiteralPath (Join-Path $Common $p[0]) -Destination (Join-Path $Work $p[1]) }
if ($Game -eq 'BO3') { [IO.File]::WriteAllText("$Work\BlackOps3.exe", 'stand-in'); [void][IO.Directory]::CreateDirectory("$Work\players"); [IO.File]::WriteAllText("$Work\players\config.ini", "FOV = `"80`"`r`n") }
$config = @{ COD1 = "$Work\Main\config.cfg"; UO = "$Work\uo\uoconfig.cfg" }[$Game]
if ($config) { [void][IO.Directory]::CreateDirectory((Split-Path $config)); [IO.File]::WriteAllText($config, "seta cg_fov `"80`"`nseta r_mode `"4`"`n") }
$start = Get-Tree
$form = Get-Window
Test-Look 'not installed'
Check 'title follows the one pattern' ($form.Text -eq "$($names[$Game]) Ultrawide")
$focus = @($form.Controls | Where-Object { $_.TabStop -and $_.CanSelect } | Sort-Object TabIndex)
$expected = @('DropList'); if ($Game -in 'BO3', 'IW') { $expected = @() }; if ($Game -in 'COD1', 'UO', 'COD2') { $expected += 'TickBox' }; if ($slider) { $expected += 'FovSlider' }; $expected += 'ActionButton'; if ($Game -eq 'AW') { $expected += 'ActionButton' }
Check "tab order: $(@($focus | ForEach-Object { $_.GetType().Name }) -join ', ')" ((@($focus | ForEach-Object { $_.GetType().Name }) -join ',') -eq ($expected -join ','))
if ('DropList' -in $expected) { Test-List $form (Get-Part $form list) }
Check 'every control that takes the focus has a name for screen readers' (!@($focus | Where-Object { !($_.AccessibilityObject.Name) }).Count)
Check 'opening writes nothing' ((Get-Tree) -eq $start)
Check "slider: $slider" (($null -ne (Get-Part $form fov)) -eq $slider)
$named = $assembly.GetType('Running').GetField('Named', $windowFlags); $named.SetValue($null, [Func[string, bool]] { param($n) $true })
Click apply
Check "refused while the game runs: $((Get-Part $form message).Text)" ((Get-Part $form message).Text -like 'Close *' -and (Get-Part $form message).ForeColor.R -eq 255 -and (Get-Tree) -eq $start)
Test-Look 'after a refusal'
$named.SetValue($null, $free)
if (!$slider) {
    Click apply; Check 'installed' ((Get-Part $form restore).Enabled -and !(Get-Part $form apply).Enabled -and (Get-Part $form message).Visible); Test-Look 'just installed'; $form.Dispose()
    $form = Get-Window; Check 'opened again: only the status' (!(Get-Part $form message).Visible -and !(Get-Part $form apply).Enabled); Test-Look 'installed'
    Click restore; Test-Look 'just removed'; Check 'removed' (!(Get-Part $form restore).Enabled -and (Get-Part $form apply).Enabled); $form.Dispose()
} else {
    $view = Get-Part $form fovView
    Check "starts at the game's own $own" ((Get-Fov) -eq $own -and (Get-Part $form fovNumber).Text -eq "$own")
    Click apply; Check "installing leaves FOV alone: $((Get-Part $form message).Text)" ((Get-Part $form message).Text -notlike '*FOV*' -and (Get-Fov) -eq $own -and (!$config -or [IO.File]::ReadAllText($config) -match 'seta cg_fov "80"'))
    $form.Dispose(); $form = Get-Window; Check "opened again: still $own, nothing to do" ((Get-Fov) -eq $own -and !(Get-Part $form apply).Enabled -and !(Get-Part $form message).Visible)
    Click restore; $form.Dispose(); $form = Get-Window; $view = Get-Part $form fovView
    Set-Fov 90; Check '90 is 139 degrees wide on 32:9' ($view.Text -eq "139$([char]176) wide on 32:9")
    Set-Fov 500; $high = Get-Fov; Set-Fov 1; Check 'range 65 to 105' ($high -eq 105 -and (Get-Fov) -eq 65)
    $steps = foreach ($key in 'Right', 'Up', 'PageUp', 'End', 'Left', 'Down', 'PageDown', 'Home') { Send-Key $key; Get-Fov }
    Check "keys: $steps" (($steps -join ',') -in '66,67,72,105,104,103,98,65', '66,67,62,105,104,103,98,65')
    Set-Fov 90; (Get-Part $form fovReset).GetType().GetMethod('OnClick', $windowFlags).Invoke((Get-Part $form fovReset), @([EventArgs]::Empty)) | Out-Null
    Check "one click goes to the game's own $own" ((Get-Fov) -eq $own -and !(Get-Part $form fovReset).Enabled)
    $target = if ($config) { $config } else { Join-Path $Work $kept[$Game] }
    $taken = @{}
    Set-Fov 90; Click apply; $taken[90] = [IO.File]::ReadAllBytes($target)
    Check "installed with 90: $((Get-Part $form message).Text)" ((Get-Part $form message).Text -like '*90*' -and !(Get-Part $form apply).Enabled -and (Get-Fov) -eq 90)
    Test-Look 'just installed'; $form.Dispose(); $form = Get-Window
    Check 'opened again: 90, nothing to do' ((Get-Fov) -eq 90 -and !(Get-Part $form apply).Enabled -and !(Get-Part $form message).Visible)
    foreach ($value in 100, 65, 105, 80, 91) {
        Set-Fov $value; $offered = (Get-Part $form apply).Text; Click apply; $taken[$value] = [IO.File]::ReadAllBytes($target); $form.Dispose(); $form = Get-Window
        Check "changed later to $value with [$offered]" ($offered -eq 'Set FOV' -and (Get-Fov) -eq $value -and (Get-Part $form apply).Enabled -eq $false)
    }
    $a = $taken[100]; $b = $taken[105]
    if ($config) { $text = [Text.Encoding]::ASCII.GetString($a); $good = $text -match 'seta cg_fov "100"' -and $text.Replace('"100"', '"105"') -eq [Text.Encoding]::ASCII.GetString($b) }
    else {
        $diff = @(for ($i = 0; $i -lt $a.Length; $i++) { if ($a[$i] -ne $b[$i]) { $i } }); $good = $false
        foreach ($at in ($diff[0] - 3)..$diff[0]) { if ([BitConverter]::ToSingle($a, $at) -eq 100 -and [BitConverter]::ToSingle($b, $at) -eq 105 -and $diff[-1] -lt $at + 4) { $good = $true } }
    }
    Check 'between 100 and 105 only that one number differs in the file' ($a.Length -eq $b.Length -and $good)
    $list = Get-Part $form list; $list.SelectedIndex = 0; Click apply; $form.Dispose(); $form = Get-Window
    Check 'another ratio keeps the FOV' ((Get-Part $form list).SelectedIndex -eq 0 -and (Get-Fov) -eq 91)
    foreach ($wrong in 64, 106, 1000) {
        $before = Get-Tree; $game_ = $assembly.GetType('Game'); $refused = $false
        try {
            if ($game_.GetField('Fov', $windowFlags)) { $game_.GetField('Fov', $windowFlags).SetValue($null, $wrong); $arguments = if ($config) { @([int]0, [int]0, $false) } else { @([int]0, [int]0) }; [void]$game_.GetMethod('Change', $windowFlags).Invoke($null, $arguments) }
            else { $m = $game_.GetMethod('ChangeWithFov', $windowFlags); $arguments = @([int]0, [int]0, [int]$wrong); if ($m.GetParameters().Count -eq 4) { $arguments += 65 }; [void]$m.Invoke($null, $arguments) }
        } catch { $refused = $_.Exception.GetBaseException() -is [ArgumentOutOfRangeException] }
        finally { if ($game_.GetField('Fov', $windowFlags)) { $game_.GetField('Fov', $windowFlags).SetValue($null, -1) } }
        Check "$wrong is refused and nothing changes" ($refused -and (Get-Tree) -eq $before)
    }
    Click restore; Test-Look 'just removed'; $form.Dispose()
    $form = Get-Window; Check "removed and opened again: the player's 91 is remembered" ((Get-Fov) -eq 91 -and !(Get-Part $form restore).Enabled)
    Click apply; $form.Dispose(); $form = Get-Window; Check 'added again: 91 is set, nothing to do' ((Get-Fov) -eq 91 -and !(Get-Part $form apply).Enabled -and !(Get-ChildItem $Work -Filter 'COD-Ultrawide-FOV-*.txt'))
    Click restore; $form.Dispose(); $form = Get-Window; Set-Fov $own; Click apply; $form.Dispose(); $form = Get-Window; Check "added again at the game's $own" ((Get-Fov) -eq $own -and !(Get-Part $form apply).Enabled)
    Click restore; $form.Dispose(); $form = Get-Window; Check "removed: back at $own" ((Get-Fov) -eq $own -and !(Get-ChildItem $Work -Filter 'COD-Ultrawide-FOV-*.txt')); $form.Dispose()
    if ($config) { Check 'removing puts the former FOV back' ([IO.File]::ReadAllText($config) -match 'seta cg_fov "80"') }
    Check 'removing gives back the original files' (@($start -split "`n" | Where-Object { (Get-Tree) -notlike "*$_*" }).Count -eq 0)
    if ($Old) {
        $assembly = Open-Installer $Old; $form = Get-Window; Click apply; $form.Dispose()
        $assembly = Open-Installer; $form = Get-Window
        Check "over the older public installer FOV starts at $own" ((Get-Fov) -eq $own)
        Set-Fov 91; Check "and the change is offered [$((Get-Part $form apply).Text)]" (Get-Part $form apply).Enabled
        Click apply; $form.Dispose(); $form = Get-Window; Check '91 is installed' ((Get-Fov) -eq 91 -and !(Get-Part $form apply).Enabled)
        $after = (Get-FileHash -LiteralPath $target).Hash; Click restore
        Check 'removing gives back the original files again' (@($start -split "`n" | Where-Object { (Get-Tree) -notlike "*$_*" }).Count -eq 0)
        $form.Dispose(); $form = Get-Window; Click apply; Check 'and leaves the same file as a fresh install' ($after -eq (Get-FileHash -LiteralPath $target).Hash); $form.Dispose()
    }
}
"$($script:count) checks, $($script:fail) failed"
if ($script:fail) { exit 1 }
