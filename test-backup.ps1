# Exercise the real menu and backup path on an isolated copy, never in the game folder.
param(
    [Parameter(Mandatory)][ValidateSet('MW2','MW3','WaW','COD4','BO1','BO2')][string]$Game,
    [Parameter(Mandatory)][string]$OriginalFile,
    [switch]$UseRelease,
    [switch]$Preview
)
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Windows.Forms
[Windows.Forms.Application]::EnableVisualStyles()
$processName,$suffix = switch ($Game) {
    'MW2'  { 'iw4sp', '.original-25374375.bak' }
    'MW3'  { 'iw5sp', '.original-24615914.bak' }
    'BO1'  { 'BlackOps', '.original-87954.bak' }
    'BO2'  { 't6sp', '.original-26246181.bak' }
    'COD4' { 'iw3sp', '.ultrawide.bak' }
    'WaW'  { 'CoDWaW', '.ultrawide.bak' }
}
if (Get-Process -Name $processName -ErrorAction SilentlyContinue) { throw "Close $processName before testing." }
$toolName = if ($Game -in 'MW2','MW3') { "$Game-Ultrawide.exe" } else { "$Game-Ultrawide-Experimental.exe" }
$source = Join-Path $PSScriptRoot $toolName
if (!$UseRelease) {
    & (Join-Path $PSScriptRoot 'build.ps1') | Out-Null
    $source = Join-Path $PSScriptRoot "bin\$toolName"
}
$stock = (Get-FileHash -LiteralPath $OriginalFile).Hash
$folder = [IO.Directory]::CreateDirectory((Join-Path ([IO.Path]::GetTempPath()) ('backup-test-'+[guid]::NewGuid().ToString('N')))).FullName
$tool = Join-Path $folder $toolName
$target = Join-Path $folder "$processName.exe"
$backup = $target + $suffix
$name = [IO.Path]::GetFileName($backup)
$form = $null
function Assert-Backup($ok,$label) {
    if (!$ok) { throw "$Game failed $label" }
    "PASS $Game $label"
}
function Get-BackupControl($field) {
    $form.GetType().GetField($field,[Reflection.BindingFlags]'Instance,NonPublic').GetValue($form)
}
function Update-BackupWindow {
    $form.GetType().GetMethod('LoadState',[Reflection.BindingFlags]'Instance,NonPublic').Invoke($form,[object[]]@($null))
    $form.Refresh()
}
function Save-BackupPreview($stage) {
    if (!$Preview) { return }
    $image = [Drawing.Bitmap]::new($form.Width,$form.Height)
    try {
        $form.DrawToBitmap($image,[Drawing.Rectangle]::new(0,0,$form.Width,$form.Height))
        $image.Save((Join-Path $PSScriptRoot "bin\$Game-$stage.png"),[Drawing.Imaging.ImageFormat]::Png)
    } finally { $image.Dispose() }
}
try {
    Copy-Item -LiteralPath $OriginalFile -Destination $target
    Copy-Item -LiteralPath $source -Destination $tool
    $asm = [Reflection.Assembly]::LoadFrom($tool)
    if ($asm.Location -ne $tool) { throw 'Use a fresh PowerShell process.' }
    $form = [Activator]::CreateInstance($asm.GetType('MenuWindow',$true),$true)
    $form.Opacity = 0
    $form.ShowInTaskbar = $false
    $form.Show()
    $form.Refresh()
    $apply = Get-BackupControl 'apply'
    $restore = Get-BackupControl 'restore'
    $status = Get-BackupControl 'backupStatus'
    $list = Get-BackupControl 'list'
    $list.SelectedIndex = 4
    Assert-Backup ($apply.Enabled -and !$restore.Enabled -and !(Test-Path -LiteralPath $backup) -and
        $status.Text.Contains($name) -and $status.Text.Contains('on apply')) 'opening shows planned filename without writing'
    Save-BackupPreview 'before'
    # Simulate an occupied backup path after the menu has already opened.
    [void][IO.Directory]::CreateDirectory($backup)
    try {
        $method = $asm.GetType('Game').GetMethod('Change',[Reflection.BindingFlags]'Static,NonPublic')
        $blocked = $false
        try { $method.Invoke($null,[object[]]@(-1,4)) }
        catch { if ($_.Exception.GetBaseException() -isnot [IO.IOException]) { throw }; $blocked = $true }
        Assert-Backup ($blocked -and (Get-FileHash -LiteralPath $target).Hash -eq $stock) 'blocked backup path leaves game untouched'
        Update-BackupWindow
        Assert-Backup (!$apply.Enabled -and !$restore.Enabled) 'unavailable backup path disables actions'
    } finally { [IO.Directory]::Delete($backup) }
    Update-BackupWindow
    $list.SelectedIndex = 4
    $apply.PerformClick()
    Assert-Backup ($restore.Enabled -and $status.Text.Contains('Backup verified') -and $status.Text.Contains($name) -and
        (Get-FileHash -LiteralPath $backup).Hash -eq $stock -and (Get-FileHash -LiteralPath $target).Hash -ne $stock) 'apply saves the original and confirms its name'
    Save-BackupPreview 'active'
    $timestamp = [DateTime]::UtcNow.AddDays(-10)
    [IO.File]::SetLastWriteTimeUtc($backup,$timestamp)
    $stamp = [IO.File]::GetLastWriteTimeUtc($backup)
    $list.SelectedIndex = 1
    $apply.PerformClick()
    Assert-Backup ($restore.Enabled -and [IO.File]::GetLastWriteTimeUtc($backup) -eq $stamp -and
        (Get-FileHash -LiteralPath $backup).Hash -eq $stock) 'switch preserves backup bytes and timestamp'
    $restore.PerformClick()
    Assert-Backup (!$restore.Enabled -and (Get-FileHash -LiteralPath $target).Hash -eq $stock -and
        (Get-FileHash -LiteralPath $backup).Hash -eq $stock -and $status.Text.Contains('Backup verified')) 'restore keeps the original backup'
    $list.SelectedIndex = 4
    $apply.PerformClick()
    Assert-Backup ($restore.Enabled -and [IO.File]::GetLastWriteTimeUtc($backup) -eq $stamp) 'reapply reuses existing backup'
    [IO.File]::Delete($backup)
    Update-BackupWindow
    Assert-Backup (!$apply.Enabled -and !$restore.Enabled -and $status.Text.Contains($name) -and
        !(Test-Path -LiteralPath $backup)) 'missing original never replaced with patched bytes'
    [IO.File]::WriteAllBytes($backup,[byte[]](1,2,3))
    Update-BackupWindow
    Assert-Backup (!$apply.Enabled -and !$restore.Enabled -and ([IO.FileInfo]$backup).Length -eq 3) 'truncated backup preserved and rejected'
    Assert-Backup (!(Get-ChildItem -LiteralPath $folder -Filter '*.tmp') -and
        (Get-FileHash -LiteralPath $OriginalFile).Hash -eq $stock) 'no leftover staging files or changes to supplied input'
} finally {
    if ($form) { $form.Dispose() }
    foreach ($file in @($target,$backup)) { [IO.File]::Delete($file) }
    try { [IO.File]::Delete($tool); [IO.Directory]::Delete($folder) }
    catch { Write-Verbose "Loaded patcher retained until process exit at $tool" }
}
