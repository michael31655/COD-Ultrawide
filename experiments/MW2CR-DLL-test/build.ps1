# Builds the MW2 Campaign Remastered DLL and its test installer. Not part of build.ps1 or release.ps1 in the project root.
# -GameProfile takes the game constants. The default is mod\profile.rs, written by profile.py. While that
# is empty, the DLL only passes calls through and the installer refuses to install.
param([string]$GameProfile = (Join-Path $PSScriptRoot 'mod\profile.rs'), [string]$Out = (Join-Path $PSScriptRoot 'bin'))
$ErrorActionPreference = 'Stop'
$root = Split-Path (Split-Path $PSScriptRoot)
New-Item -ItemType Directory -Force $Out | Out-Null
# The DLL and the installer always come from the same profile.
& "$PSScriptRoot\mod\build.ps1" -GameProfile $GameProfile -Out "$Out\hid.dll" | Out-Null
$text = [IO.File]::ReadAllText((Resolve-Path -LiteralPath $GameProfile).ProviderPath)
function Get-Constant($name, $pattern) {
  $m = [regex]::Matches($text, "(?m)^const ${name}: [^=]+ = ($pattern);")
  if ($m.Count -ne 1) { throw "$name is missing from the profile." }
  $m[0].Groups[1].Value }
$profiled = Get-Constant PROFILED 'true|false'; $size = Get-Constant EXE_SIZE '\d+'
$hash = Get-Constant EXE_SHA256 '"[0-9A-F]*"'; $build = Get-Constant GAME_VERSION '"[\w.-]*"'
if ($profiled -eq 'true' -and ($size -eq '0' -or $hash.Length -ne 66 -or $build -eq '""')) { throw 'The profile is incomplete.' }
"internal static partial class Game`n{`n    static readonly bool Profiled = $profiled;`n    const string GameVersion = $build, Original = $hash;`n    const int Size = $size;`n}" |
  Set-Content "$Out\Profile.generated.cs" -Encoding ascii
# Use the shared menu in its mod-file form with this build's wording. The shared file is not changed.
$menu = [IO.File]::ReadAllText("$root\shared\Menu.cs").Replace("`r`n", "`n")
$edits = @(
  # 2560 x 1080 is the game's own 64:27 limit, so it needs no mod. That value means check only here.
  @('        new Preset("21:9", 2560, 1080, "    /    5120 x 2160"),
', ''),
  @('        new Preset("32:9", 3840, 1080, "    /    5120 x 1440    /    7680 x 2160")
', '        new Preset("32:9", 3840, 1080, "    /    5120 x 1440    /    7680 x 2160"),
        new Preset("Check only", 2560, 1080, "Changes nothing, only writes a log")
'),
  @('        Modes = width + " x " + height + extra;', '        Modes = family == "Check only" ? extra : width + " x " + height + extra;'),
  @('            list.SelectedIndex = Game.Choices.Length - 1;', '            list.SelectedIndex = Game.Preferred();'),
  @('            if (Game.OldPatch) { apply.Enabled = true; apply.BackColor = Lime; }
            apply.Text = !installed ? "Install mod" : list.SelectedIndex == current ? "Installed" : "Change ratio";',
    '            if (Game.OldPatch || (Game.Outdated && !Game.RestoreOnly)) { apply.Enabled = true; apply.BackColor = Lime; }
            apply.Text = !installed ? "Install mod" : Game.Outdated ? "Update mod" : list.SelectedIndex == current ? "Installed" : "Change ratio";'),
  @('            current = Game.Detect();
', '            current = Game.Detect();
            // Antivirus could remove the file right after a successful install.
            if (result != null && current >= 0 != result.StartsWith("Mod installed", StringComparison.Ordinal)) result = null;
'),
  @('"The game EXE has changed since this mod was made, so the mod does nothing. Click Remove mod."', '"MW2CR.exe is missing or not the version the mod was made for. Click Remove mod."'),
  @('Text = "Advanced Warfare Ultrawide";', 'Text = "MW2 Campaign Remastered Ultrawide - DLL TEST BUILD";'),
  @('"ADVANCED WARFARE   /   2014     \u2022     CAMPAIGN"', '"MW2 CAMPAIGN REMASTERED   /   2020     \u2022     DLL TEST BUILD"'),
  @('            backupStatus.ForeColor = current >= 0 ? Lime : Color.White;
            backupStatus.Text = current >= 0
                ? "Mod installed    /    hid.dll" : "Mod not installed    /    s1_sp64_ship.exe is never changed";
            state.Text = current >= 0 ? "Mod ratio    /    " + Game.Choices[current] : "Game ratio    /    Not changed";',
    '            backupStatus.ForeColor = current >= 0 ? Lime : Color.White;
            backupStatus.Text = current >= 0
                ? "Mod installed    /    hid.dll" : "Mod not installed    /    MW2CR.exe is never changed";
            state.Text = current >= 0 ? "Mod ratio    /    " + Game.Choices[current] : "Game ratio    /    Not changed";'),
  @('                    ? "Keep the in-game aspect ratio on Auto. Close the game before changing or removing the mod. Remove the mod before playing multiplayer."
                    : "Install adds one file, hid.dll, to this folder. Keep the in-game aspect ratio on Auto. Remove the mod before playing multiplayer.");',
    '                    ? Game.Outdated ? "The installed mod file is damaged or from another test build. Click Update mod to replace it."
                        : (Game.CheckOnly(current) ? "Check only: nothing is changed. " : "Mod active. ") + "At your own risk: bans for modifying game data can be permanent and can cover your other Call of Duty games. Remove the mod when you are done testing."
                    : "BAN RISK: Activision''s policy covers this game and bars software that modifies game data, which this does. Bans can be permanent and can cover your other Call of Duty games. No campaign exemption is given. Install adds one file, hid.dll. Use Check only for the first run.");'),
  @('state.Text = "Check the game file";
            backupStatus.Text = "Mod file    /    hid.dll";', 'state.Text = Game.Ready ? "Check the game file" : "No game profile yet";
            backupStatus.Text = "Mod file    /    hid.dll";'),
  # Room for the full ban risk text.
  @('ClientSize = new Size(540, 483);', 'ClientSize = new Size(540, 507);'),
  @('message = Caption("", 24, 288, 492, 74, 14, Muted);', 'message = Caption("", 24, 288, 492, 98, 14, Muted);'),
  @('backupStatus = Caption("", 26, 361, 488, 39, 14, Lime, true);', 'backupStatus = Caption("", 26, 385, 488, 39, 14, Lime, true);'),
  @('button.SetBounds(x, 416, 236, 44);', 'button.SetBounds(x, 440, 236, 44);'),
  @('"Mod removed. The game is back to how it was. You can delete COD-Ultrawide-AW.log too."', '"Mod removed. The game is back to how it was. You can delete COD-Ultrawide-MW2CR.log too."'),
  @('"Mod installed. Start the campaign from Steam and keep the aspect ratio on Auto. To undo, close the game and click Remove mod."', '"Mod installed. Start the game from Battle.net with Aspect Ratio on Auto. At your own risk: bans for modifying game data can be permanent and can cover your other Call of Duty games."')
)
foreach ($e in $edits) {
  $old = $e[0].Replace("`r`n", "`n"); $new = $e[1].Replace("`r`n", "`n")
  if (($menu.Length - $menu.Replace($old, '').Length) -ne $old.Length) { throw "Menu text not found exactly once: $old" }
  $menu = $menu.Replace($old, $new)
}
$generated = Join-Path $Out 'Menu.generated.cs'
[IO.File]::WriteAllText($generated, $menu, (New-Object Text.UTF8Encoding $true))
& C:\Windows\Microsoft.NET\Framework64\v4.0.30319\csc.exe /nologo /codepage:65001 /target:winexe /platform:x64 /optimize+ /define:AW `
  "/resource:$Out\hid.dll,mod.dll" "/out:$Out\MW2CR-DLL-test-installer.exe" $generated "$Out\Profile.generated.cs" "$PSScriptRoot\MW2CR-DLL-test.cs"
if ($LASTEXITCODE) { throw 'Build failed' }
if ($profiled -eq 'false') { 'EMPTY PROFILE: this installer refuses to install anything.' }
Get-FileHash "$Out\MW2CR-DLL-test-installer.exe", "$Out\hid.dll" | Select-Object Hash, Path
