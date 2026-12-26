# Builds IW-Ultrawide-patcher.exe from the shared menu and mod\dsound.dll.
# Run mod\build.ps1 first if the DLL source changed.
$ErrorActionPreference = 'Stop'
$root = Split-Path (Split-Path $PSScriptRoot)
$out = Join-Path $PSScriptRoot 'bin'
New-Item -ItemType Directory -Force $out | Out-Null
# Use the shared menu in its mod-file form with this build's wording. The shared file is not changed.
$menu = [IO.File]::ReadAllText("$root\shared\Menu.cs").Replace("`r`n", "`n")
$edits = @(
  # One entry instead of a list of ratios: the mod takes the screen's shape from the game.
  @('    public override string ToString() { return Family + "     |     " + Modes; }', '    public override string ToString() { return Modes; }'),
  @('        new Preset("21:9", 2560, 1080, "    /    5120 x 2160"),
        new Preset("21:9", 3440, 1440),
        new Preset("24:10", 3840, 1600),
        new Preset("32:10", 3840, 1200, "    /    5120 x 1600"),
        new Preset("32:9", 3840, 1080, "    /    5120 x 1440    /    7680 x 2160")
', '        new Preset("AUTO", Screen.PrimaryScreen.Bounds.Width, Screen.PrimaryScreen.Bounds.Height)
'),
  @('        Modes = width + " x " + height + extra;', '        Modes = "Automatic, follows the resolution set in the game";'),
  @('            if (Game.OldPatch) { apply.Enabled = true; apply.BackColor = Lime; }
            apply.Text = !installed ? "Install mod" : list.SelectedIndex == current ? "Installed" : "Change ratio";',
    '            if (Game.OldPatch || (Game.Outdated && !Game.RestoreOnly)) { apply.Enabled = true; apply.BackColor = Lime; }
            apply.Text = !installed ? "Install mod" : Game.Outdated ? "Update mod" : "Installed";'),
  @('            current = Game.Detect();
', '            current = Game.Detect();
            // Antivirus could remove the file right after a successful install.
            if (result != null && current >= 0 != result.StartsWith("Mod installed", StringComparison.Ordinal)) result = null;
'),
  @('"The game EXE has changed since this mod was made, so the mod does nothing. Click Remove mod."', '"iw7_ship.exe is missing or not the version the mod was made for. Click Remove mod."'),
  @('Text = "Advanced Warfare Ultrawide";', 'Text = "Infinite Warfare Ultrawide";'),
  @('"ADVANCED WARFARE   /   2014     \u2022     CAMPAIGN"', '"INFINITE WARFARE   /   2016     \u2022     CAMPAIGN"'),
  @('            backupStatus.ForeColor = current >= 0 ? Lime : Color.White;
            backupStatus.Text = current >= 0
                ? "Mod installed    /    hid.dll" : "Mod not installed    /    s1_sp64_ship.exe is never changed";
            state.Text = current >= 0 ? "Mod ratio    /    " + Game.Choices[current] : "Game ratio    /    Not changed";',
    '            backupStatus.ForeColor = current >= 0 ? Lime : Color.White;
            backupStatus.Text = current >= 0
                ? "Mod installed    /    dsound.dll" : "Mod not installed    /    iw7_ship.exe is never changed";
            state.Text = current < 0 ? "Game HUD    /    Not changed" : Game.Outdated ? "Mod version    /    Needs an update" : "Mod version    /    Up to date";'),
  @('                    ? "Keep the in-game aspect ratio on Auto. Close the game before changing or removing the mod. Remove the mod before playing multiplayer."
                    : "Install adds one file, hid.dll, to this folder. Keep the in-game aspect ratio on Auto. Remove the mod before playing multiplayer.");',
    '                    ? Game.Outdated ? "The installed mod file is damaged or from another version. Close the game and click Update mod."
                        : "The HUD fix is installed and starts on. F9 turns it off and on while you play. Remove the mod before playing multiplayer or Zombies."
                    : "Install adds dsound.dll, which corrects the stretched HUD. Ban risk: multiplayer and Zombies use the same EXE, so play only the campaign and remove the mod before going online.");'),
  @('backupStatus.Text = "Mod file    /    hid.dll"', 'backupStatus.Text = "Mod file    /    dsound.dll"'),
  @('"Mod removed. The game is back to how it was. You can delete COD-Ultrawide-AW.log too."', '"Mod removed. The game is back to how it was. You can delete COD-Ultrawide-IW.log too."'),
  @('"Mod installed. Start the campaign from Steam and keep the aspect ratio on Auto. To undo, close the game and click Remove mod."', '"Mod installed. Start the campaign from Steam. F9 turns the HUD fix off and on. Remove the mod before playing multiplayer or Zombies."')
)
foreach ($e in $edits) {
  $old = $e[0].Replace("`r`n", "`n"); $new = $e[1].Replace("`r`n", "`n")
  if (($menu.Length - $menu.Replace($old, '').Length) -ne $old.Length) { throw "Menu text not found exactly once: $old" }
  $menu = $menu.Replace($old, $new)
}
$generated = Join-Path $out 'Menu.generated.cs'
[IO.File]::WriteAllText($generated, $menu, (New-Object Text.UTF8Encoding $true))
& C:\Windows\Microsoft.NET\Framework64\v4.0.30319\csc.exe /nologo /codepage:65001 /target:winexe /platform:x64 /optimize+ /define:AW `
  "/resource:$PSScriptRoot\mod\dsound.dll,mod.dll" "/out:$out\IW-Ultrawide-patcher.exe" $generated "$PSScriptRoot\IW-DLL-test.cs"
if ($LASTEXITCODE) { throw 'Build failed' }
Get-FileHash "$out\IW-Ultrawide-patcher.exe" | Select-Object Hash
