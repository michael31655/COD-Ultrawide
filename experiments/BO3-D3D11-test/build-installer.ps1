# Builds BO3-Ultrawide-patcher.exe from the shared menu and bin\d3d11.dll. Run build.sh first if the layer changed.
# The shared menu file is not changed.
# -Test makes the private recording build from bin\clips\d3d11.dll instead. Never release that one.
param([switch]$Test)
$ErrorActionPreference = 'Stop'
$root = Split-Path (Split-Path $PSScriptRoot)
$out = Join-Path $PSScriptRoot $(if ($Test) { 'bin\clips' } else { 'bin' }); $name = if ($Test) { 'BO3-PRIVATE-TEST-patcher.exe' } else { 'BO3-Ultrawide-patcher.exe' }
if (!(Test-Path "$out\d3d11.dll")) { throw 'bin\d3d11.dll is missing. Run build.sh first.' }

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
    '            if ((Game.Outdated || installed && Game.ViewLow) && !Game.RestoreOnly) { apply.Enabled = true; apply.BackColor = Lime; }
            apply.Text = !installed ? "Install mod" : !apply.Enabled ? "Installed" : Game.Outdated ? "Update mod" : "Set view to 120";'),
  @('Text = "Advanced Warfare Ultrawide";', 'Text = "Black Ops III Ultrawide";'),
  @('"ADVANCED WARFARE   /   2014     \u2022     CAMPAIGN"', '"BLACK OPS III   /   2015     \u2022     CAMPAIGN"'),
  @('                ? "Mod installed    /    hid.dll" : "Mod not installed    /    s1_sp64_ship.exe is never changed";
            state.Text = current >= 0 ? "Mod ratio    /    " + Game.Choices[current] : "Game ratio    /    Not changed";',
    '                ? "Mod installed    /    d3d11.dll" : "Mod not installed    /    BlackOps3.exe is never changed";
            state.Text = current < 0 ? "Game picture    /    Not changed" : Game.Outdated ? "Mod version    /    Needs an update" : "Mod version    /    Up to date";'),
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
                        : Game.ViewLow
                            ? "Field of View is " + Game.View + " in the game, so objects can be missing near the sides. Close the game and click Set view to 120."
                            : Game.View != null
                                ? "Field of View is 120, as the mod needs. Remove the mod before playing multiplayer or Zombies."
                                : Game.FirstStart
                                    ? "Field of View is not set yet. Start the game once, close it and reopen this installer. Remove the mod before playing multiplayer or Zombies."
                                    : "Set Field of View to 120 in the game. Remove the mod before playing multiplayer or Zombies."
                    : "Install adds d3d11.dll and sets Field of View to 120. Saves are not touched. Ban risk: multiplayer and Zombies use the same EXE, so play only the campaign and remove the mod before going online.");'),
  @('backupStatus.Text = "Mod file    /    hid.dll"', 'backupStatus.Text = "Mod file    /    d3d11.dll"'),
  @('"Mod removed. The game is back to how it was. You can delete COD-Ultrawide-AW.log too."', 'Game.Note'),
  @('"Mod installed. Start the campaign from Steam and keep the aspect ratio on Auto. To undo, close the game and click Remove mod."',
    'Game.Note')
)
foreach ($e in $edits) {
  $old = $e[0].Replace("`r`n", "`n"); $new = $e[1].Replace("`r`n", "`n")
  if (($menu.Length - $menu.Replace($old, '').Length) -ne $old.Length) { throw "Menu text not found exactly once: $old" }
  $menu = $menu.Replace($old, $new)
}
if ($Test) { foreach ($e in @('Text = "Black Ops III Ultrawide";', 'Text = "Black Ops III PRIVATE TEST";'), @('"BLACK OPS III   /   2015     \u2022     CAMPAIGN"', '"BLACK OPS III   /   PRIVATE TEST 4"'), @('"Install mod"', '"Install test"'), @('"Update mod"', '"Install test"'), @('click Update mod.', 'click Install test.')) {
  if (!$menu.Contains($e[0])) { throw "Test text not found: $($e[0])" }; $menu = $menu.Replace($e[0], $e[1]) } }
$generated = Join-Path $out 'Menu.generated.cs'
[IO.File]::WriteAllText($generated, $menu, (New-Object Text.UTF8Encoding $true))
& C:\Windows\Microsoft.NET\Framework64\v4.0.30319\csc.exe /nologo /codepage:65001 /target:winexe /platform:x64 /optimize+ /define:AW `
  "/resource:$out\d3d11.dll,mod.dll" "/out:$out\$name" $generated "$PSScriptRoot\BO3-D3D11-test.cs"
if ($LASTEXITCODE) { throw 'Build failed' }
Get-FileHash "$out\$name" | Select-Object Hash
