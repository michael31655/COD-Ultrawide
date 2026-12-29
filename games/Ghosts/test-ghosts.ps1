param([switch]$Preview)
$ErrorActionPreference = 'Stop'
$root = Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
Add-Type -AssemblyName System.Windows.Forms
[Windows.Forms.Application]::EnableVisualStyles()
$compiler = Join-Path $env:WINDIR 'Microsoft.NET\Framework64\v4.0.30319\csc.exe'
$work = [IO.Directory]::CreateDirectory((Join-Path ([IO.Path]::GetTempPath()) ('ghosts-test-' + [guid]::NewGuid().ToString('N')))).FullName
$tool = Join-Path $work 'Ghosts-Ultrawide-patcher.exe'
$target = Join-Path $work 'iw6sp64_ship.exe'
$other = Join-Path $work 'iw6mp64_ship.exe'
$backup = $target + '.bak'
$stock = [byte[]]::new(8192)
[Text.Encoding]::ASCII.GetBytes('GHOSTS TEST DATA').CopyTo($stock,0)
foreach ($offset in 0x400,0x908) {
    [BitConverter]::GetBytes([single](16/9)).CopyTo($stock,$offset)
}
function Assert-Ghosts($ok,$label) {
    if (!$ok) { throw "Failed $label" }
    "PASS $label"
}
function Get-GhostsHash([byte[]]$data) {
    [BitConverter]::ToString([Security.Cryptography.SHA256]::Create().ComputeHash($data)).Replace('-','')
}
function Get-GhostsControl($name) {
    $window.GetType().GetField($name,[Reflection.BindingFlags]'NonPublic,Instance').GetValue($window)
}
function Refresh-GhostsWindow {
    $window.GetType().GetMethod('LoadState',[Reflection.BindingFlags]'NonPublic,Instance').Invoke($window,[object[]]@($null))
    $window.Refresh()
}
function Save-GhostsPreview($name) {
    if (!$Preview) { return }
    $folder = [IO.Directory]::CreateDirectory((Join-Path $root 'bin/Ghosts')).FullName
    $image = [Drawing.Bitmap]::new($window.Width,$window.Height)
    try {
        $window.DrawToBitmap($image,[Drawing.Rectangle]::new(0,0,$window.Width,$window.Height))
        $image.Save((Join-Path $folder "Ghosts-simulated-$name.png"),[Drawing.Imaging.ImageFormat]::Png)
    } finally { $image.Dispose() }
}
$original = Get-GhostsHash $stock
. (Join-Path $root 'tests/window.ps1')
$sources = 'Running','Presets','Title','Theme','FovSlider','Menu','Backup','SingleOffset' | ForEach-Object { Join-Path $root "shared/$_.cs" }
$window = $null
try {
    & $compiler /nologo /codepage:65001 /target:winexe /platform:x64 /optimize+ '/define:GHOSTS,GHOSTS_TEST' "/out:$tool" /r:System.Core.dll $sources (Join-Path $PSScriptRoot 'Ghosts-Ultrawide.cs') (Join-Path $PSScriptRoot 'Title.cs')
    if ($LASTEXITCODE) { throw 'Ghosts test build failed.' }
    [IO.File]::WriteAllBytes($other,$stock)
    $asm = [Reflection.Assembly]::LoadFrom($tool)
    if ($asm.Location -ne $tool) { throw 'Run in a fresh PowerShell process.' }
    $window = [Activator]::CreateInstance($asm.GetType('MenuWindow',$true),$true)
    [OffScreen]::Show($window)
    $apply = Get-GhostsControl 'apply'
    $restore = Get-GhostsControl 'restore'
    $list = Get-GhostsControl 'list'
    $status = Get-GhostsControl 'backupStatus'
    Assert-Ghosts ($window.Text -like '*simulation*') 'simulation title'
    Assert-Ghosts (!$apply.Enabled -and !$restore.Enabled -and !(Test-Path -LiteralPath $target)) 'multiplayer alone cannot enable patching'
    [IO.File]::WriteAllBytes($target,[byte[]](0x4D,0x5A))
    Refresh-GhostsWindow
    Assert-Ghosts (!$apply.Enabled -and !$restore.Enabled) 'reject incomplete file'
    $wrong = $stock.Clone()
    $wrong[256] = 1
    [IO.File]::WriteAllBytes($target,$wrong)
    Refresh-GhostsWindow
    Assert-Ghosts (!$apply.Enabled -and !$restore.Enabled -and !(Test-Path -LiteralPath $backup)) 'reject modified bytes without creating a backup'
    [IO.File]::WriteAllBytes($target,$stock)
    Refresh-GhostsWindow
    Assert-Ghosts ($apply.Enabled -and !$restore.Enabled -and !(Test-Path -LiteralPath $backup)) 'menu opens without writes'
    Assert-Ghosts ($list.Items.Count -eq 5 -and $list.SelectedIndex -eq 4 -and $list.Text.Contains('5120 x 1440')) 'five presets with 32:9 default'
    Assert-Ghosts ($status.Text.Contains([IO.Path]::GetFileName($backup))) 'exact backup name shown'
    Save-GhostsPreview 'before'
    $ratios = @((2560/1080),(3440/1440),(3840/1600),(3840/1200),(5120/1440))
    foreach ($i in 4,0,1,2,3,4) {
        $list.SelectedIndex = $i
        $apply.PerformClick()
        $expected = $stock.Clone()
        [BitConverter]::GetBytes([single]$ratios[$i]).CopyTo($expected,0x908)
        Assert-Ghosts ((Get-FileHash -LiteralPath $target).Hash -eq (Get-GhostsHash $expected) -and
            (Get-FileHash -LiteralPath $backup).Hash -eq $original -and $status.Text.Contains('Backup verified') -and
            $restore.Enabled -and !$apply.Enabled) "preset $i exact output, preserved decoy and backup"
    }
    Save-GhostsPreview 'active'
    $patched = (Get-FileHash -LiteralPath $target).Hash
    [IO.File]::Delete($backup)
    Refresh-GhostsWindow
    Assert-Ghosts (!$restore.Enabled -and !$apply.Enabled -and !(Test-Path -LiteralPath $backup)) 'no replacement backup from patched bytes'
    [IO.File]::WriteAllBytes($backup,$wrong)
    Refresh-GhostsWindow
    Assert-Ghosts (!$restore.Enabled -and !$apply.Enabled -and (Get-FileHash -LiteralPath $target).Hash -eq $patched) 'corrupt backup blocks changes'
    [IO.File]::WriteAllBytes($backup,$stock)
    Refresh-GhostsWindow
    $restore.PerformClick()
    Assert-Ghosts ((Get-FileHash -LiteralPath $target).Hash -eq $original -and (Get-FileHash -LiteralPath $backup).Hash -eq $original) 'byte-identical restore with retained backup'
    Assert-Ghosts ((Get-FileHash -LiteralPath $other).Hash -eq $original) 'multiplayer decoy untouched'
    Assert-Ghosts (!(Get-ChildItem -LiteralPath $work -Filter '*.tmp')) 'temporary files cleaned up'
} finally {
    if ($window) { $window.Dispose() }
    foreach ($file in @($target,$backup,$other)) { [IO.File]::Delete($file) }
    try { [IO.File]::Delete($tool); [IO.Directory]::Delete($work) }
    catch { Write-Verbose "Loaded test assembly may remain at $tool" }
}
