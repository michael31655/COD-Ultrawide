param([string[]]$Game, [double[]]$Scale = @(1, 1.5), [switch]$FovTest, [string]$Common = 'R:\SteamLibrary\steamapps\common', [string]$Out, [string]$Work)
$ErrorActionPreference = 'Stop'
if (!$Work) {
    foreach ($one in $Game) {
        $temp = Join-Path ([IO.Path]::GetTempPath()) ('look-' + [guid]::NewGuid().ToString('N'))
        [void][IO.Directory]::CreateDirectory($temp)
        $call = "& '$PSCommandPath' -Game $one -Scale $($Scale -join ',') -Common '$Common' -Work '$temp'" + $(if ($FovTest) { ' -FovTest' }) + $(if ($Out) { " -Out '$Out'" })
        powershell -NoProfile -ExecutionPolicy Bypass -Command $call
        Remove-Item -LiteralPath $temp -Recurse -Force
    }
    return
}
. "$PSScriptRoot\window.ps1"
$root = Split-Path $PSScriptRoot
if (!$Out) { $Out = Join-Path $root 'preview' }
[void][IO.Directory]::CreateDirectory($Out)
. "$PSScriptRoot\originals.ps1"
$mods = @{ AW = 'hid.dll'; BO1 = 'XINPUT1_3.dll'; BO2 = 'faultrep.dll'; BO3 = 'd3d11.dll'; IW = 'dsound.dll'; WaW = 'faultrep.dll' }
$problems = 0
function Save-State([string]$Id, [string]$Folder, $Assembly, [string]$State, $Refuse) {
    $form = New-InstallerWindow $Assembly
    try {
        if ($Refuse) { Invoke-Window $form Refused @([IO.IOException]::new($Refuse)) }
        [OffScreen]::Show($form)
        foreach ($s in $Scale) {
            Set-WindowScale $form $s
            $message = Get-Part $form message
            foreach ($name in , 'backupStatus') {
                $l = Get-Part $form $name
                if ([Windows.Forms.TextRenderer]::MeasureText($l.Text, $l.Font).Width -gt $l.Width - $l.Padding.Horizontal) { $script:problems++; "TOO WIDE $Id $State $s $($l.Text)" }
            }
            if ([Windows.Forms.TextRenderer]::MeasureText($message.Text, $message.Font, (New-Object Drawing.Size ($message.Width - $message.Padding.Horizontal), 0), 'WordBreak').Height -gt $message.Height) { $script:problems++; "TOO LONG $Id $State $s $($message.Text)" }
            [OffScreen]::Save($form, (Join-Path $Out "$Id-$State-$([int]($s * 100)).png"))
        }
        "$Id $State [$((Get-Part $form apply).Text)] $((Get-Part $form backupStatus).Text) | $((Get-Part $form message).Text)"
    } finally { $form.Dispose() }
}
foreach ($id in $Game) {
    $exe = if ($FovTest) { "$root\bin\$id\fov-test\$id-Ultrawide-FOV-test.exe" } else { "$root\bin\$id\$id-Ultrawide-patcher.exe" }
    $name = if ($FovTest) { "$id-fov-test" } else { $id }
    $folder = $Work
    $file = Join-Path $folder (Split-Path $exe -Leaf)
    Copy-Item -LiteralPath $exe -Destination $file
    $assembly = [Reflection.Assembly]::Load([IO.File]::ReadAllBytes($file))
    if (!$assembly.Location) { $assembly = [Reflection.Assembly]::LoadFile($file) }
    $settings = $assembly.GetType('Settings')
    if ($settings) { $settings.GetField('ScalingInUse', $windowFlags).SetValue($null, [Func[bool]] { $false }) }
    Save-State $name $folder $assembly 'wrong-folder'
    foreach ($pair in $files[$id]) { $p = $pair.Split('|'); Copy-Item -LiteralPath (Join-Path $Common $p[0]) -Destination (Join-Path $folder $p[1]) }
    if ($id -eq 'BO3') { [IO.File]::WriteAllText("$folder\BlackOps3.exe", 'stand-in'); [void][IO.Directory]::CreateDirectory("$folder\players"); [IO.File]::WriteAllText("$folder\players\config.ini", "FOV = `"80`"`r`n") }
    if ($id -in 'COD1', 'UO') {
        $config = if ($id -eq 'COD1') { 'Main\config.cfg' } else { 'uo\uoconfig.cfg' }
        [void][IO.Directory]::CreateDirectory((Split-Path "$folder\$config"))
        [IO.File]::WriteAllText("$folder\$config", "seta cg_fov `"80`"`r`nseta r_mode `"4`"`r`n")
    }
    Save-State $name $folder $assembly 'not-installed'
    $form = New-InstallerWindow $assembly
    Invoke-Window $form RunChange @([int](Get-Part $form list).SelectedIndex)
    [OffScreen]::Show($form)
    foreach ($s in $Scale) { Set-WindowScale $form $s; [OffScreen]::Save($form, (Join-Path $Out "$name-just-installed-$([int]($s * 100)).png")) }
    "$name just-installed [$((Get-Part $form apply).Text)] $((Get-Part $form message).Text)"
    $form.Dispose()
    Save-State $name $folder $assembly 'installed'
    if ($mods[$id]) {
        $target = Join-Path $folder $mods[$id]
        if (Test-Path -LiteralPath $target) {
            $bytes = [IO.File]::ReadAllBytes($target); $bytes[$bytes.Length - 1] = $bytes[$bytes.Length - 1] -bxor 1; [IO.File]::WriteAllBytes($target, $bytes)
            Save-State $name $folder $assembly 'update'
        }
    }
}
"problems: $problems"
