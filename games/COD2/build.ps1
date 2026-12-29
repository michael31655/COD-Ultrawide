# Builds the Call of Duty 2 installer. Not part of build.ps1 or release.ps1 in the project root.
$ErrorActionPreference = 'Stop'
$root = Split-Path (Split-Path $PSScriptRoot)
$out = Join-Path $PSScriptRoot 'bin'
New-Item -ItemType Directory -Force $out | Out-Null
# Use the shared menu with this build's wording. The shared file is not changed.
$menu = [IO.File]::ReadAllText("$root\shared\Menu.cs").Replace("`r`n", "`n")
$edits = @(
  @('internal static readonly Preset[] Choices', 'internal static Preset[] Choices'),
  @('            current = Game.Detect();', '            current = Game.Detect();
            while (list.Items.Count < Game.Choices.Length) list.Items.Add(Game.Choices[list.Items.Count]);'),
  @('            current = -2;', '            current = -2;
            while (list.Items.Count < Game.Choices.Length) list.Items.Add(Game.Choices[list.Items.Count]);'),
  @('    public readonly float Ratio;
', '    public readonly float Ratio;
    public readonly int Width, Height;
'),
  @('        Ratio = (float)width / height;', '        Ratio = (float)width / height; Width = width; Height = height;'),
  @('        new Preset("21:9", 2560, 1080, "    /    5120 x 2160"),', '        new Preset("21:9", 2560, 1080), new Preset("21:9", 5120, 2160),'),
  @('        new Preset("32:10", 3840, 1200, "    /    5120 x 1600"),', '        new Preset("32:10", 3840, 1200), new Preset("32:10", 5120, 1600),'),
  @('        new Preset("32:9", 3840, 1080, "    /    5120 x 1440    /    7680 x 2160")', '        new Preset("32:9", 3840, 1080), new Preset("32:9", 7680, 2160), new Preset("32:9", 5120, 1440)'),
  @('Text = "MW2 Ultrawide";', 'Text = "Call of Duty 2 Ultrawide";'),
  @('"MW2   /   2009     \u2022     SINGLE PLAYER"', '"CALL OF DUTY 2   /   2005     \u2022     CAMPAIGN"'),
  @('"Your patch is active. Select another preset to switch ratios or restore the original file. Keep the in-game aspect ratio on Auto."',
    '(Game.Outdated || Game.SettingsToDo(current) == "Update patch" ? "An older version is installed. Click Update patch." : Game.SettingsToDo(current) != "" ? "File patched, but the game''s settings differ from this size. Click Set resolution." : "Patch active and resolution set. Start the campaign from Steam. Close the game before changing the size or restoring.")'),
  @('"Choose your in-game resolution above. Keep aspect ratio on Auto. Patching backs up iw4sp.exe and invalidates its digital signature until restored."',
    '"Changes gfx_d3d_x86_s.dll and sets the resolution and subtitle position in your campaign profile. Both can be undone. The game EXE and multiplayer stay original."'),
  @('"Original restored and verified. Your backup stays in this folder for future use."', 'Game.Report'),
  @('"Patch verified. Use your native resolution on Auto or 16:9. To undo, close the game and click Restore original."', 'Game.Report'),
  @("#if MW3`n        if (current >= 0 && list.SelectedIndex == current)", "        if (current >= 0 && list.SelectedIndex == current && (Game.Outdated || Game.SettingsToDo(current) != `"`"))`n        {`n            apply.Enabled = true;`n            apply.BackColor = Lime;`n            apply.Text = Game.Outdated ? `"Update patch`" : Game.SettingsToDo(current);`n        }`n#if MW3`n        if (current >= 0 && list.SelectedIndex == current)"),
  @('restore.Enabled = current >= 0;', 'restore.Enabled = current >= 0 || (current == -1 && Game.HasRecord);')
)
foreach ($e in $edits) {
  $e = @($e[0].Replace("`r`n", "`n"), $e[1].Replace("`r`n", "`n"))
  if (($menu.Length - $menu.Replace($e[0], '').Length) -ne $e[0].Length) { throw "Menu text not found exactly once: $($e[0])" }
  $menu = $menu.Replace($e[0], $e[1])
}
$generated = Join-Path $out 'Menu.generated.cs'
[IO.File]::WriteAllText($generated, $menu, (New-Object Text.UTF8Encoding $true))
& C:\Windows\Microsoft.NET\Framework64\v4.0.30319\csc.exe /nologo /codepage:65001 /target:winexe /platform:x64 /optimize+ /r:System.Core.dll /define:COD2TEST `
  "/out:$out\COD2-Ultrawide-patcher.exe" $generated "$root\shared\Backup.cs" "$PSScriptRoot\COD2-Ultrawide.cs" "$PSScriptRoot\Settings.cs" "$PSScriptRoot\Sizes.cs"
if ($LASTEXITCODE) { throw 'Build failed' }
Get-FileHash "$out\COD2-Ultrawide-patcher.exe" | Select-Object Hash
