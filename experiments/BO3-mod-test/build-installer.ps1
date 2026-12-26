# Builds BO3-Ultrawide-patcher.exe from the shared menu and the mod files in bin\zone.
# Run build.ps1 first if the mod itself changed. Needs no Mod Tools. The shared menu file is not changed.
$ErrorActionPreference = 'Stop'
$root = Split-Path (Split-Path $PSScriptRoot)
$out = Join-Path $PSScriptRoot 'bin'
$zone = Join-Path $out 'zone'
$files = @(Get-ChildItem -LiteralPath $zone -File)
if ($files.Name -notcontains 'cp_mod.ff' -or $files.Name -notcontains 'workshop.json') { throw 'bin\zone is incomplete. Run build.ps1 first.' }

$menu = [IO.File]::ReadAllText("$root\shared\Menu.cs").Replace("`r`n", "`n")
$edits = @(
  # One entry instead of a list of ratios: the game already knows the screen's shape.
  @('    public override string ToString() { return Family + "     |     " + Modes; }', '    public override string ToString() { return Modes; }'),
  @('        new Preset("21:9", 2560, 1080, "    /    5120 x 2160"),
        new Preset("21:9", 3440, 1440),
        new Preset("24:10", 3840, 1600),
        new Preset("32:10", 3840, 1200, "    /    5120 x 1600"),
        new Preset("32:9", 3840, 1080, "    /    5120 x 1440    /    7680 x 2160")
', '        new Preset("AUTO", Screen.PrimaryScreen.Bounds.Width, Screen.PrimaryScreen.Bounds.Height)
'),
  @('        Modes = width + " x " + height + extra;', '        Modes = "Automatic, follows the resolution set in the game";'),
  @('            current = Game.Detect();
', '            current = Game.Detect();
            // Antivirus could remove a file right after a successful install.
            if (result != null && current >= 0 != result.StartsWith("Mod installed", StringComparison.Ordinal)) result = null;
'),
  @('            if (Game.OldPatch) { apply.Enabled = true; apply.BackColor = Lime; }
            apply.Text = !installed ? "Install mod" : list.SelectedIndex == current ? "Installed" : "Change ratio";',
    '            if (Game.Outdated && !Game.RestoreOnly) { apply.Enabled = true; apply.BackColor = Lime; }
            apply.Text = !installed ? "Install mod" : apply.Enabled ? "Update mod" : "Installed";'),
  @('Text = "Advanced Warfare Ultrawide";', 'Text = "Black Ops III Ultrawide - Test build";'),
  @('"ADVANCED WARFARE   /   2014     \u2022     CAMPAIGN"', '"BLACK OPS III   /   2015     \u2022     CAMPAIGN     \u2022     TEST BUILD"'),
  @('                ? "Mod installed    /    hid.dll" : "Mod not installed    /    s1_sp64_ship.exe is never changed";
            state.Text = current >= 0 ? "Mod ratio    /    " + Game.Choices[current] : "Game ratio    /    Not changed";',
    '                ? "Mod installed    /    mods\\" + Game.ModName : "Mod not installed    /    BlackOps3.exe is never changed";
            state.Text = current < 0 ? "Test 3    /    Not installed" : Game.Outdated ? "Test 3    /    Needs an update" : "Test 3    /    Installed";'),
  @('            message.Text = Game.RestoreOnly
                ? "The game EXE has changed since this mod was made, so the mod does nothing. Click Remove mod."
                : result ?? (current >= 0
                    ? "Keep the in-game aspect ratio on Auto. Close the game before changing or removing the mod. Remove the mod before playing multiplayer."
                    : "Install adds one file, hid.dll, to this folder. Keep the in-game aspect ratio on Auto. Remove the mod before playing multiplayer.");',
    '            message.Text = Game.RestoreOnly
                ? "BlackOps3.exe is not in this folder. Only Remove mod is available."
                : result ?? (current >= 0
                    ? Game.Outdated
                        ? "The installed copy is from another build or is damaged. Close the game and click Update mod."
                        : "Turn it on in the game: Mods on the main menu, then COD Ultrawide test. Turn it off there before multiplayer or Zombies."
                    : "This test build looks for the cause of the stretching. It does not fix it yet. Install adds a folder in mods. Your saves are not touched.");'),
  @('backupStatus.Text = "Mod file    /    hid.dll"', 'backupStatus.Text = "Mod folder    /    mods\\" + Game.ModName'),
  @('"Mod removed. The game is back to how it was. You can delete COD-Ultrawide-AW.log too."', '"Mod removed. Your saves, other mods and BlackOps3.exe were not touched."'),
  @('"Mod installed. Start the campaign from Steam and keep the aspect ratio on Auto. To undo, close the game and click Remove mod."',
    '"Mod installed. One more step: start the game, open Mods on the main menu and click COD Ultrawide test. Then play the campaign."')
)
foreach ($e in $edits) {
  $old = $e[0].Replace("`r`n", "`n"); $new = $e[1].Replace("`r`n", "`n")
  if (($menu.Length - $menu.Replace($old, '').Length) -ne $old.Length) { throw "Menu text not found exactly once: $old" }
  $menu = $menu.Replace($old, $new)
}
$generated = Join-Path $out 'Menu.generated.cs'
[IO.File]::WriteAllText($generated, $menu, (New-Object Text.UTF8Encoding $true))
$resources = $files | ForEach-Object { "/resource:$($_.FullName),zone/$($_.Name)" }
& C:\Windows\Microsoft.NET\Framework64\v4.0.30319\csc.exe /nologo /codepage:65001 /target:winexe /platform:x64 /optimize+ /define:AW `
  @resources "/out:$out\BO3-Ultrawide-patcher.exe" $generated "$PSScriptRoot\BO3-Ultrawide.cs"
if ($LASTEXITCODE) { throw 'Build failed' }
Get-FileHash "$out\BO3-Ultrawide-patcher.exe" | Select-Object Hash
