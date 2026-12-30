param([Parameter(Mandatory)][string]$OriginalFile, [switch]$UseRelease, [switch]$Preview)
$ErrorActionPreference = 'Stop'
function Assert-Idle { if (Get-Process s1_sp64_ship, s1_mp64_ship -ErrorAction SilentlyContinue) { throw 'Close Advanced Warfare before testing.' } }
Assert-Idle
Add-Type -AssemblyName System.Windows.Forms, System.Drawing
[Windows.Forms.Application]::EnableVisualStyles()
. (Join-Path $PSScriptRoot 'paths.ps1')
. (Join-Path $PSScriptRoot 'window.ps1')
$project = Split-Path $PSScriptRoot -Parent
$stock = 'A30A1100F040FF2A248657784ED9CA7173C446614AB4AE5EA24B31BC4CC1FF56'
function Hash($p) { (Get-FileHash -LiteralPath $p).Hash }
function Check($ok, $label) { if (!$ok) { throw "AW failed $label" }; "PASS AW $label" }
Check ((Hash $OriginalFile) -eq $stock) 'reference SHA-256'
$source = Get-PatcherPath AW -UseRelease:$UseRelease
$folder = [IO.Directory]::CreateDirectory((Join-Path ([IO.Path]::GetTempPath()) ('aw-test-' + [guid]::NewGuid().ToString('N')))).FullName
$game = Join-Path $folder 's1_sp64_ship.exe'
$mod = Join-Path $folder 'hid.dll'
$form = $null
$fields = [Reflection.BindingFlags]'Instance,NonPublic'
$statics = [Reflection.BindingFlags]'Static,NonPublic'
function Control($name) { $form.GetType().GetField($name, $fields).GetValue($form) }
function Reload { [void]$form.GetType().GetMethod('LoadState', $fields).Invoke($form, [object[]]@($null)) }
Add-Type @'
using System; using System.Text; using System.Runtime.InteropServices;
public static class WarningBox {
    delegate bool Each(IntPtr window, IntPtr data);
    [DllImport("user32.dll")] static extern bool EnumThreadWindows(uint thread, Each each, IntPtr data);
    [DllImport("user32.dll")] static extern bool EnumChildWindows(IntPtr window, Each each, IntPtr data);
    [DllImport("kernel32.dll")] static extern uint GetCurrentThreadId();
    [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern int GetClassName(IntPtr window, StringBuilder text, int size);
    [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern int GetWindowText(IntPtr window, StringBuilder text, int size);
    [DllImport("user32.dll")] static extern bool PostMessage(IntPtr window, uint message, IntPtr a, IntPtr b);
    static string seen = "";
    static readonly System.Windows.Forms.Timer Timer = new System.Windows.Forms.Timer();
    static WarningBox() { Timer.Interval = 50; Timer.Tick += delegate { Close(); }; }
    static void Close() {
        EnumThreadWindows(GetCurrentThreadId(), delegate(IntPtr window, IntPtr data) {
            StringBuilder name = new StringBuilder(64); GetClassName(window, name, 64);
            if (name.ToString() != "#32770") return true;
            EnumChildWindows(window, delegate(IntPtr child, IntPtr more) {
                StringBuilder text = new StringBuilder(512); GetWindowText(child, text, 512); seen += text + " "; return true; }, IntPtr.Zero);
            PostMessage(window, 0x10, IntPtr.Zero, IntPtr.Zero);
            return true;
        }, IntPtr.Zero);
    }
    public static void Start() { seen = ""; Timer.Start(); }
    public static string Stop() { Timer.Stop(); return seen.Trim(); }
}
'@ -ReferencedAssemblies System.Windows.Forms
function Press($button) {
    Assert-Idle
    [WarningBox]::Start()
    try { $button.PerformClick() } finally { $box = [WarningBox]::Stop() }
    if ($box) { throw "AW showed a warning box: $box" }
}
function Refused([int]$from, [int]$to) {
    try { [void]$change.Invoke($null, [object[]]@($from, $to)); return $false }
    catch {
        $cause = $_.Exception.GetBaseException()
        if ($cause -isnot [IO.IOException] -and $cause -isnot [UnauthorizedAccessException]) { throw }
        return $true
    }
}
function Save($name) {
    if (!$Preview) { return }
    $form.Refresh()
    $image = New-Object Drawing.Bitmap $form.Width, $form.Height
    $form.DrawToBitmap($image, (New-Object Drawing.Rectangle 0, 0, $form.Width, $form.Height))
    $image.Save((Join-Path ([IO.Directory]::CreateDirectory((Join-Path $project 'bin\AW')).FullName) "$name.png"), [Drawing.Imaging.ImageFormat]::Png)
    $image.Dispose()
}
try {
    Copy-Item -LiteralPath $OriginalFile -Destination $game
    Copy-Item -LiteralPath $source -Destination $folder
    $asm = [Reflection.Assembly]::LoadFrom((Join-Path $folder 'AW-Ultrawide-patcher.exe'))
    $change = $asm.GetType('Game', $true).GetMethod('Change', $statics)
    $form = [Activator]::CreateInstance($asm.GetType('MenuWindow', $true), $true)
    $form.StartPosition = 'Manual'; $form.Location = New-Object Drawing.Point -20000, -20000
    [OffScreen]::Show($form)
    $apply = Control apply; $restore = Control restore; $list = Control list; $status = Control backupStatus; $message = Control message
    Check ($form.Text -eq 'Advanced Warfare Ultrawide' -and $list.SelectedIndex -eq 4 -and $list.Items.Count -eq 5) 'title, presets and 32:9 default'
    Check ($apply.Enabled -and $apply.Text -eq 'Install mod' -and !$restore.Enabled -and $restore.Text -eq 'Remove mod' -and
        !(Test-Path -LiteralPath $mod) -and $status.Text.StartsWith('Mod not installed')) 'opening writes nothing'
    Save 'before'
    Press $apply
    Check ((Test-Path -LiteralPath $mod) -and (Hash $game) -eq $stock -and $apply.Text -eq 'Installed' -and !$apply.Enabled -and
        $restore.Enabled -and $status.Text.StartsWith('Mod installed')) 'install adds the mod and leaves the EXE alone'
    Save 'active'
    $have = [IO.File]::ReadAllBytes($mod)
    $built = [IO.File]::ReadAllBytes((Join-Path $project 'games\AW\ratio\hid.dll'))
    $latin = [Text.Encoding]::GetEncoding(28591)
    $at = $latin.GetString($built).IndexOf('COD-ULTRAWIDE-AW') + 20
    Check ($latin.GetString($built).LastIndexOf('COD-ULTRAWIDE-AW') + 20 -eq $at) 'one settings tag'
    foreach ($i in 0..4) {
        $list.SelectedIndex = $i
        Check ($apply.Enabled -and $apply.Text -eq 'Change ratio') "preset $i can be selected"
        Press $apply
        $have = [IO.File]::ReadAllBytes($mod)
        $expected = [byte[]]$built.Clone()
        [BitConverter]::GetBytes([single]$list.Items[$i].Ratio).CopyTo($expected, $at)
        Check ([BitConverter]::ToString($have) -eq [BitConverter]::ToString($expected) -and (Hash $game) -eq $stock) "preset $i changes only the ratio"
    }
    $lock = [IO.File]::Open($mod, 'Open', 'Read', 'Read')
    try { $refused = Refused 4 3 } finally { $lock.Dispose() }
    Reload
    Check ($refused -and $list.SelectedIndex -eq 4 -and !(Get-ChildItem -LiteralPath $folder -Filter *.tmp)) 'a locked mod file survives and leaves no temporary file'
    $form.Dispose()
    $form = [Activator]::CreateInstance($asm.GetType('MenuWindow', $true), $true)
    $form.StartPosition = 'Manual'; $form.Location = New-Object Drawing.Point -20000, -20000
    [OffScreen]::Show($form)
    $apply = Control apply; $restore = Control restore; $list = Control list; $status = Control backupStatus; $message = Control message
    Check ($list.SelectedIndex -eq 4 -and $apply.Text -eq 'Installed' -and $restore.Enabled) 'reopening finds the installed ratio'
    [IO.File]::WriteAllBytes($game, [byte[]](0x4D, 0x5A)); Reload
    Check (!$apply.Enabled -and !$list.Enabled -and $restore.Enabled -and $message.Text.Contains('Click Remove mod') -and (Refused 4 1)) 'an updated game allows removal only'
    Press $restore
    Check (!(Test-Path -LiteralPath $mod) -and !$apply.Enabled -and !$restore.Enabled -and $message.Text.StartsWith('Mod removed. Unknown version') -and (Refused -1 4)) 'removal works and an unknown EXE cannot be modded'
    Remove-Item -LiteralPath $game; Reload
    Check (!$apply.Enabled -and !$restore.Enabled -and $message.Text.Contains('same folder')) 'missing game is explained'
    Copy-Item -LiteralPath $OriginalFile -Destination $game
    [IO.File]::WriteAllText($mod, 'another mod'); $other = Hash $mod; Reload
    Check (!$apply.Enabled -and !$restore.Enabled -and $message.Text.Contains('Another mod is using hid.dll') -and (Refused -1 4) -and (Refused 4 -1) -and
        (Hash $mod) -eq $other) 'another mod is never replaced or removed'
    Remove-Item -LiteralPath $mod; Reload
    $named = $asm.GetType('Running', $true).GetField('Named', $statics); $real = $named.GetValue($null)
    foreach ($running in 's1_sp64_ship', 's1_mp64_ship') {
        $named.SetValue($null, [Func[string, bool]] { param($name) $name -eq $running }.GetNewClosure())
        Check ((Refused -1 4) -and !(Test-Path -LiteralPath $mod)) "nothing changes while $running is running"
    }
    $named.SetValue($null, $real)
    $vram = Control vram
    $vramChange = $asm.GetType('Game', $true).GetMethod('ChangeVram', $statics)
    $missing = $false; try { [void]$vramChange.Invoke($null, [object[]]@($true)) } catch { $missing = $_.Exception.GetBaseException().Message.StartsWith('There is no settings file') }
    Check ($missing -and $vram.Text -eq 'Apply fixes for high vram gpus') 'a missing settings file is explained'
    $players = [IO.Directory]::CreateDirectory((Join-Path $folder 'players2')).FullName
    $config = Join-Path $players 'config.cfg'
    $latin = [Text.Encoding]::GetEncoding(28591)
    $stockText = "// test$([char]0xE9)`nseta in_mouse `"1`"`nseta r_videoMemoryScale `"1`"`nseta sm_cacheSunShadow `"Enabled`"`nseta name `"x`"`nseta sm_cacheSpotShadows `"Enabled`"`n"
    [IO.File]::WriteAllText($config, $stockText, $latin); Reload
    Press $apply; Press $restore
    Check ([IO.File]::ReadAllText($config, $latin) -ceq $stockText -and @(Get-ChildItem -LiteralPath $players).Count -eq 1) 'installing leaves the settings alone'
    Press $vram
    $fixed = $stockText.Replace('Scale "1"', 'Scale "0"').Replace('Enabled', 'Disabled')
    Check ([IO.File]::ReadAllText($config, $latin) -ceq $fixed -and [IO.File]::ReadAllText("$config.before-high-vram.bak", $latin) -ceq $stockText -and
        $vram.Text -eq 'Undo fixes for high vram gpus' -and !(Test-Path -LiteralPath $mod)) 'the button changes three settings and nothing else'
    Save 'vram'
    [IO.File]::WriteAllText($config, $fixed.Replace('name "x"', 'name "y"'), $latin); Reload
    Press $vram
    Check ([IO.File]::ReadAllText($config, $latin) -ceq $stockText.Replace('name "x"', 'name "y"') -and @(Get-ChildItem -LiteralPath $players).Count -eq 1 -and
        $vram.Text -eq 'Apply fixes for high vram gpus') 'undo puts only those settings back'
    [IO.File]::WriteAllText($config, "seta name `"x`"", $latin); Reload; Press $vram
    Check ([IO.File]::ReadAllText($config, $latin).StartsWith("seta name `"x`"`nseta r_videoMemoryScale `"0`"`n")) 'missing settings are added'
    [IO.File]::WriteAllText($config, $fixed, $latin); Remove-Item -LiteralPath "$config.before-high-vram.bak"; Reload
    Check (!$vram.Enabled -and $vram.Text -eq 'Fixes for high vram gpus are on') 'settings made by hand are recognised'
    [IO.File]::WriteAllText($config, "seta name `"x`"`nseta r_mode `"1000x100`"`nseta r_fullscreen `"1`"`n", $latin); Reload; Press $apply
    $sized = [IO.File]::ReadAllText($config, $latin)
    Check ($sized -match '^seta name "x"\nseta r_mode "(\d+)x(\d+)"\nseta r_fullscreen "1"\n$') 'install gives Fullscreen the size of the screen and changes nothing else'
    "  screen $($Matches[1]) x $($Matches[2])"; $half = "seta r_mode `"$([int]$Matches[1] / 2)x$([int]$Matches[2] / 2)`"`n"
    Press $restore; [IO.File]::WriteAllText($config, $half, $latin); Reload; Press $apply
    Check ([IO.File]::ReadAllText($config, $latin) -ceq $half -and @(Get-ChildItem -LiteralPath $players).Count -eq 1) 'a size of the right shape stays'
    Press $restore
    Remove-Item -LiteralPath $config
    Reload
    $fov = Control fov
    if ($fov) {
        $note = Join-Path $folder 'COD-Ultrawide-FOV-2014.txt'
        $number = $fov.GetType().GetProperty('Value', $fields)
        function Slide($to) { $number.SetValue($fov, [int]$to, $null) }
        function Slid { $number.GetValue($fov, $null) }
        function ModFov { [BitConverter]::ToSingle([IO.File]::ReadAllBytes($mod), $at + 4) }
        Slide 90; Press $apply
        Check ((ModFov) -eq 90 -and !(Test-Path -LiteralPath $note)) 'the slider sets the FOV'
        [IO.File]::WriteAllText($note, '80'); Reload
        Check ((Slid) -eq 80 -and $apply.Text -eq 'Installed') 'a choice made in the game is shown'
        $list.SelectedIndex = 3; Press $apply
        Check ((Slid) -eq 80 -and (ModFov) -eq 80 -and !(Test-Path -LiteralPath $note)) 'changing the ratio keeps the choice made in the game'
        [IO.File]::WriteAllText($note, '75'); Reload; Slide 100; Press $apply
        Check ((ModFov) -eq 100 -and !(Test-Path -LiteralPath $note) -and (Slid) -eq 100) 'the slider wins over an older choice'
        [IO.File]::WriteAllText($note, '80'); Reload; Press $restore
        Check ((Slid) -eq 80 -and [IO.File]::ReadAllText($note) -eq '80') 'removing the mod keeps the number'
        Remove-Item -LiteralPath $note; Reload; $list.SelectedIndex = 4
    }
    Press $apply; Press $restore
    Check (!(Test-Path -LiteralPath $mod) -and $apply.Enabled -and (Hash $game) -eq $stock) 'install and remove leave the folder as it was'
    Check (!(Get-ChildItem -LiteralPath $folder -File | Where-Object { $_.Name -notin 's1_sp64_ship.exe', 'AW-Ultrawide-patcher.exe' })) 'no leftover files'
} finally {
    if ($form) { $form.Dispose() }
    Get-ChildItem -LiteralPath $folder -Recurse -File | ForEach-Object { try { $_.Delete() } catch { } }
}
