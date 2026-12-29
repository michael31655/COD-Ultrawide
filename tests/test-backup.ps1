param(
    [Parameter(Mandatory)][ValidateSet('MW2','MW3','WaW','COD4','BO2','Ghosts')][string]$Game,
    [Parameter(Mandatory)][string]$OriginalFile,
    [switch]$UseRelease,
    [switch]$Preview
)
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Windows.Forms
[Windows.Forms.Application]::EnableVisualStyles()
$processName,$suffix = switch ($Game) {
    'Ghosts' { 'iw6sp64_ship', '.original-24723416.bak' }
    'MW2'  { 'iw4sp', '.original-25374375.bak' }
    'MW3'  { 'iw5sp', '.original-24615914.bak' }
    'BO2'  { 't6sp', '.original-26246181.bak' }
    'COD4' { 'iw3sp', '.ultrawide.bak' }
    'WaW'  { 'CoDWaW', '.ultrawide.bak' }
}
if (Get-Process -Name $processName -ErrorAction SilentlyContinue) { throw "Close $processName before testing." }
. (Join-Path $PSScriptRoot 'paths.ps1')
. (Join-Path $PSScriptRoot 'window.ps1')
$source = Get-PatcherPath $Game -UseRelease:$UseRelease
$toolName = Split-Path $source -Leaf
$stock = (Get-FileHash -LiteralPath $OriginalFile).Hash
$ratioFile = $Game -eq 'WaW' -and $stock -eq '732900D158982C33E3121F0B86D22230BE79839BBCBFE3BDFC1238F408A7D64D'
$folder = [IO.Directory]::CreateDirectory((Join-Path ([IO.Path]::GetTempPath()) ('backup-test-'+[guid]::NewGuid().ToString('N')))).FullName
$tool = Join-Path $folder $toolName
$target = Join-Path $folder "$processName.exe"
$legacy = $target + $suffix
$backup = $target + '.bak'
$name = [IO.Path]::GetFileName($backup)
$form = $null
function Assert-Backup($ok,$label) {
    if (!$ok) { throw "$Game failed $label" }
    "PASS $Game $label"
}
function New-BackupWindow {
    $window = [Activator]::CreateInstance($asm.GetType('MenuWindow',$true),$true)
    [OffScreen]::Show($window)
    $window.Refresh()
    return $window
}
function Get-BackupControl($field) {
    $form.GetType().GetField($field,[Reflection.BindingFlags]'Instance,NonPublic').GetValue($form)
}
function Set-OwnFov {
    $slider = Get-BackupControl 'fov'
    if ($slider) { $slider.GetType().GetProperty('Value',[Reflection.BindingFlags]'Instance,NonPublic').SetValue($slider, 65, $null) }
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
        $dest = [IO.Directory]::CreateDirectory((Join-Path (Split-Path $PSScriptRoot -Parent) "bin\$Game")).FullName
        $image.Save((Join-Path $dest "$stage.png"),[Drawing.Imaging.ImageFormat]::Png)
    } finally { $image.Dispose() }
}
try {
    Copy-Item -LiteralPath $OriginalFile -Destination $target
    Copy-Item -LiteralPath $source -Destination $tool
    $asm = [Reflection.Assembly]::LoadFrom($tool)
    if ($asm.Location -ne $tool) { throw 'Use a fresh PowerShell process.' }
    $form = New-BackupWindow
    $apply = Get-BackupControl 'apply'
    $restore = Get-BackupControl 'restore'
    $status = Get-BackupControl 'backupStatus'
    $list = Get-BackupControl 'list'
    $previewPanel = Get-BackupControl 'preview'
    $title = @{ MW2='Modern Warfare 2'; MW3='Modern Warfare 3'; WaW='World at War'; COD4='Call of Duty 4'; BO2='Black Ops II'; Ghosts='Ghosts' }[$Game] + ' Ultrawide'
    $expectedModes = @(
        '21:9|2560x1080/5120x2160','21:9|3440x1440','24:10|3840x1600',
        '32:10|3840x1200/5120x1600','32:9|3840x1080/5120x1440/7680x2160'
    )
    $modes = @($list.Items | ForEach-Object { $_.ToString() -replace '\s','' })
    Assert-Backup ($form.Text -eq $title -and $list.SelectedIndex -eq 4 -and
        ($modes -join ',') -eq ($expectedModes -join ',')) 'game title, all five menu options and default without config'
    Assert-Backup ($list.AccessibleName -eq 'Aspect ratio and resolution' -and $previewPanel.Visible -and
        $apply.Text -eq $(if ($ratioFile) { 'Install mod' } else { 'Apply patch' }) -and
        $restore.Text -eq $(if ($ratioFile) { 'Remove mod' } else { 'Restore original' }) -and
        $previewPanel.Bottom -le $list.Top -and $list.Bottom -le $status.Top -and
        $status.Bottom -le $apply.Top -and $apply.Left -gt $restore.Right -and
        $restore.Top -eq $apply.Top) 'preview, selector, backup and buttons share the same layout'
    if ($ratioFile) {
        $library = Join-Path $folder 'faultrep.dll'
        try {
            Assert-Backup ($apply.Enabled -and !$restore.Enabled -and $status.Text.Contains('Mod not installed') -and !(Test-Path -LiteralPath $backup) -and
                !(Test-Path -LiteralPath $library)) 'opening writes nothing'
            Save-BackupPreview 'before'
            $apply.PerformClick()
            Assert-Backup ((Test-Path -LiteralPath $library) -and $restore.Enabled -and $apply.Text -eq 'Installed' -and
                (Get-FileHash -LiteralPath $target).Hash -eq $stock -and !(Test-Path -LiteralPath $backup) -and
                $status.Text.Contains('Mod installed')) 'install adds only the mod file'
            Save-BackupPreview 'active'
            $restore.PerformClick()
            Assert-Backup (!(Test-Path -LiteralPath $library) -and $apply.Enabled -and !$restore.Enabled -and
                (Get-FileHash -LiteralPath $target).Hash -eq $stock) 'restore removes the ratio file'
            $patched = [IO.File]::ReadAllBytes($OriginalFile)
            [BitConverter]::GetBytes([single](32/9)).CopyTo($patched,0x4AFAC0)
            [IO.File]::WriteAllBytes($target,$patched)
            Copy-Item -LiteralPath $OriginalFile -Destination $legacy
            Update-BackupWindow
            Assert-Backup ($apply.Enabled -and $apply.Text -eq 'Install mod' -and $restore.Enabled -and
                $restore.Text -eq 'Restore original') 'older file edit can be repaired'
            $apply.PerformClick()
            Assert-Backup ((Get-FileHash -LiteralPath $target).Hash -eq $stock -and (Test-Path -LiteralPath $library) -and
                (Get-FileHash -LiteralPath $legacy).Hash -eq $stock) 'apply repairs an older file edit'
        } finally { [IO.File]::Delete($library) }
        return
    }
    $list.SelectedIndex = 4
    Assert-Backup ($apply.Enabled -and !$restore.Enabled -and !(Test-Path -LiteralPath $backup) -and
        $status.Text.Contains($name) -and $status.Text.Contains('on apply')) 'opening shows planned filename without writing'
    Save-BackupPreview 'before'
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
    Set-OwnFov
    $apply.PerformClick()
    Assert-Backup ($restore.Enabled -and $status.Text.Contains('Backup verified') -and $status.Text.Contains($name) -and
        (Get-FileHash -LiteralPath $backup).Hash -eq $stock -and (Get-FileHash -LiteralPath $target).Hash -ne $stock) 'apply saves the original and confirms its name'
    Save-BackupPreview 'active'
    if ($Game -eq 'MW3') {
        $activeHash = 'A1547C8B61EF3C40A309DB38BBC6EBF20726121C5D1FCC06C91ECD0D2CC82F8B'
        $oldHash = '52CE866ED5830853CD4204ADB807B7713A5BD60A795EB62FE87F1E84326C8109'
        Assert-Backup (!$apply.Enabled -and $apply.Text -eq 'Already applied' -and (Get-FileHash -LiteralPath $target).Hash -eq $activeHash) 'new patch includes the HUD and movie fixes'
        $bytes = [IO.File]::ReadAllBytes($OriginalFile)
        foreach ($offset in 0x1BCEF3, 0x1BCFDC) { [BitConverter]::GetBytes([single](32/9)).CopyTo($bytes,$offset) }
        [IO.File]::WriteAllBytes($target,$bytes)
        Assert-Backup ((Get-FileHash -LiteralPath $target).Hash -eq $oldHash) 'older aspect-only patch rebuilt'
        $form.Dispose()
        $form = New-BackupWindow
        $apply = Get-BackupControl 'apply'
        $restore = Get-BackupControl 'restore'
        $status = Get-BackupControl 'backupStatus'
        $list = Get-BackupControl 'list'
        Save-BackupPreview 'legacy'
        Assert-Backup ($list.SelectedIndex -eq 4 -and $apply.Text -eq 'Update patch' -and $apply.Enabled -and $restore.Enabled) 'existing 32:9 patch can update'
        $apply.PerformClick()
        Assert-Backup ((Get-FileHash -LiteralPath $target).Hash -eq $activeHash -and (Get-FileHash -LiteralPath $backup).Hash -eq $stock) 'update leaves the original intact'
    }
    $timestamp = [DateTime]::UtcNow.AddDays(-10)
    [IO.File]::SetLastWriteTimeUtc($backup,$timestamp)
    $stamp = [IO.File]::GetLastWriteTimeUtc($backup)
    $list.SelectedIndex = 1
    $apply.PerformClick()
    Assert-Backup ($restore.Enabled -and [IO.File]::GetLastWriteTimeUtc($backup) -eq $stamp -and
        (Get-FileHash -LiteralPath $backup).Hash -eq $stock) 'switch preserves backup bytes and timestamp'
    $form.Dispose()
    $form = New-BackupWindow
    $apply = Get-BackupControl 'apply'
    $restore = Get-BackupControl 'restore'
    $status = Get-BackupControl 'backupStatus'
    $list = Get-BackupControl 'list'
    $correctAction = !$apply.Enabled -and $apply.Text -eq 'Already applied'
    Assert-Backup ($list.SelectedIndex -eq 1 -and $correctAction -and
        $restore.Enabled -and $status.Text.Contains('Backup verified') -and $status.Text.Contains($name)) 'reopen detects the active preset and saved backup'
    $prior = (Get-FileHash -LiteralPath $target).Hash
    $lock = [IO.File]::Open($target,[IO.FileMode]::Open,[IO.FileAccess]::Read,[IO.FileShare]::Read)
    try {
        $blocked = $false
        try { $method.Invoke($null,[object[]]@(1,4)) }
        catch {
            $cause = $_.Exception.GetBaseException()
            if ($cause -isnot [IO.IOException] -and $cause -isnot [UnauthorizedAccessException]) { throw }
            $blocked = $true
        }
    } finally { $lock.Dispose() }
    Assert-Backup ($blocked -and (Get-FileHash -LiteralPath $target).Hash -eq $prior -and
        (Get-FileHash -LiteralPath $backup).Hash -eq $stock -and
        !(Get-ChildItem -LiteralPath $folder -Filter '*.tmp')) 'locked game survives failed replacement with intact backup and no temporary files'
    $restore.PerformClick()
    Assert-Backup (!$restore.Enabled -and (Get-FileHash -LiteralPath $target).Hash -eq $stock -and
        (Get-FileHash -LiteralPath $backup).Hash -eq $stock -and $status.Text.Contains('Backup verified')) 'restore keeps the original backup'
    $list.SelectedIndex = 4
    $apply.PerformClick()
    Assert-Backup ($restore.Enabled -and [IO.File]::GetLastWriteTimeUtc($backup) -eq $stamp) 'reapply reuses existing backup'
    [IO.File]::Move($backup,$legacy)
    Update-BackupWindow
    Assert-Backup ($restore.Enabled -and $status.Text.Contains([IO.Path]::GetFileName($legacy)) -and
        !(Test-Path -LiteralPath $backup)) 'opening a legacy patch verifies the old backup without writing'
    $restore.PerformClick()
    Assert-Backup ((Get-FileHash -LiteralPath $target).Hash -eq $stock -and
        (Get-FileHash -LiteralPath $backup).Hash -eq $stock -and $status.Text.Contains($name) -and
        (Get-FileHash -LiteralPath $legacy).Hash -eq $stock -and [IO.File]::GetLastWriteTimeUtc($legacy) -eq $stamp) 'restore creates the short backup and leaves the old one intact'
    $list.SelectedIndex = 4
    $apply.PerformClick()
    $corrupt = [IO.File]::ReadAllBytes($backup)
    $corrupt[128] = $corrupt[128] -bxor 1
    [IO.File]::WriteAllBytes($backup,$corrupt)
    Update-BackupWindow
    Assert-Backup (!$apply.Enabled -and !$restore.Enabled -and !$list.Enabled -and
        (Get-FileHash -LiteralPath $target).Hash -ne $stock) 'same-size corrupt backup disables the menu'
    Assert-Backup ((Get-FileHash -LiteralPath $legacy).Hash -eq $stock -and
        !$restore.Enabled) 'corrupt short backup takes precedence without damaging old backup'
    [IO.File]::Delete($backup)
    [IO.File]::WriteAllBytes($legacy,$corrupt)
    Update-BackupWindow
    Assert-Backup (!$apply.Enabled -and !$restore.Enabled -and !(Test-Path -LiteralPath $backup)) 'corrupt legacy backup is never promoted'
    [IO.File]::Delete($legacy)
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
    foreach ($file in @($target,$backup,$legacy)) { [IO.File]::Delete($file) }
    try { [IO.File]::Delete($tool); [IO.Directory]::Delete($folder) }
    catch { Write-Verbose "Loaded patcher retained until process exit at $tool" }
}
