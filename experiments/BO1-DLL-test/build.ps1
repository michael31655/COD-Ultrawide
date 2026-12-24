# Builds the BO1 DLL test installer. Not part of build.ps1 or release.ps1 in the project root.
# Run mod\build.ps1 first if the DLL source changed.
$ErrorActionPreference = 'Stop'
$root = Split-Path (Split-Path $PSScriptRoot)
$out = Join-Path $PSScriptRoot 'bin'
New-Item -ItemType Directory -Force $out | Out-Null
# Use the shared menu in its mod-file form with this build's wording. The shared file is not changed.
$menu = [IO.File]::ReadAllText("$root\shared\Menu.cs").Replace("`r`n", "`n")
$edits = @(
  @('            if (Game.OldPatch) { apply.Enabled = true; apply.BackColor = Lime; }
            apply.Text = !installed ? "Install mod" : list.SelectedIndex == current ? "Installed" : "Change ratio";',
    '            if (Game.OldPatch || (Game.Outdated && !Game.RestoreOnly)) { apply.Enabled = true; apply.BackColor = Lime; }
            apply.Text = !installed ? "Install mod" : Game.Outdated ? "Update mod" : list.SelectedIndex == current ? "Installed" : "Change ratio";'),
  @('            current = Game.Detect();
', '            current = Game.Detect();
            // Antivirus could remove the file right after a successful install.
            if (result != null && current >= 0 != result.StartsWith("Mod installed", StringComparison.Ordinal)) result = null;
'),
  @('"The game EXE has changed since this mod was made, so the mod does nothing. Click Remove mod."', '"This BlackOps.exe is not the version the mod was made for. Click Remove mod."'),
  @('Text = "Advanced Warfare Ultrawide";', 'Text = "Black Ops Ultrawide - DLL TEST BUILD";'),
  @('"ADVANCED WARFARE   /   2014     \u2022     CAMPAIGN"', '"BLACK OPS   /   2010     \u2022     SINGLE PLAYER     \u2022     DLL TEST BUILD"'),
  @('            backupStatus.ForeColor = current >= 0 ? Lime : Color.White;
            backupStatus.Text = current >= 0
                ? "Mod installed    /    hid.dll" : "Mod not installed    /    s1_sp64_ship.exe is never changed";
            state.Text = current >= 0 ? "Mod ratio    /    " + Game.Choices[current] : "Game ratio    /    Not changed";',
    '            bool modded = current >= 0 && !Game.OldPatch;
            backupStatus.ForeColor = modded ? Lime : Color.White;
            backupStatus.Text = modded ? "Mod installed    /    XINPUT1_3.dll"
                : Game.OldPatch ? "BlackOps.exe has an earlier patch" : "Mod not installed    /    BlackOps.exe is original";
            state.Text = (modded ? "Mod ratio    /    " : Game.OldPatch ? "EXE patch    /    " : "Game ratio    /    ")
                + (current >= 0 ? Game.Choices[current].ToString() : "Original 16:9");'),
  @('                    ? "Keep the in-game aspect ratio on Auto. Close the game before changing or removing the mod. Remove the mod before playing multiplayer."
                    : "Install adds one file, hid.dll, to this folder. Keep the in-game aspect ratio on Auto. Remove the mod before playing multiplayer.");',
    '                    ? Game.OldPatch
                        ? "Click Install mod. It puts the original BlackOps.exe back first, then adds the mod with the ratio and the HUD margin."
                        : Game.Outdated ? "The installed mod file is damaged or from another test build. Click Update mod to replace it."
                        : "Ratio and HUD margin active. Keep the in-game aspect ratio on Auto. Close the game before changing or removing the mod. Remove the mod before playing multiplayer."
                    : "Install adds one file, XINPUT1_3.dll, to this folder. It sets the ratio and a small HUD margin. BlackOps.exe stays original.");'),
  @('backupStatus.Text = "Mod file    /    hid.dll"', 'backupStatus.Text = "Mod file    /    XINPUT1_3.dll"'),
  @('"Mod removed. The game is back to how it was. You can delete COD-Ultrawide-AW.log too."', '"Mod removed. BlackOps.exe is original, so the regular patcher works again. You can delete COD-Ultrawide-BO1.log too."'),
  @('"Mod installed. Start the campaign from Steam and keep the aspect ratio on Auto. To undo, close the game and click Remove mod."', '"Mod installed and BlackOps.exe is original. Start the game from Steam. To undo, close the game and click Remove mod."')
)
foreach ($e in $edits) {
  $old = $e[0].Replace("`r`n", "`n"); $new = $e[1].Replace("`r`n", "`n")
  if (($menu.Length - $menu.Replace($old, '').Length) -ne $old.Length) { throw "Menu text not found exactly once: $old" }
  $menu = $menu.Replace($old, $new)
}
$generated = Join-Path $out 'Menu.generated.cs'
[IO.File]::WriteAllText($generated, $menu, (New-Object Text.UTF8Encoding $true))
& C:\Windows\Microsoft.NET\Framework64\v4.0.30319\csc.exe /nologo /codepage:65001 /target:winexe /platform:x64 /optimize+ /define:AW `
  "/resource:$PSScriptRoot\mod\xinput1_3.dll,mod.dll" "/out:$out\BO1-DLL-test-installer.exe" $generated "$PSScriptRoot\BO1-DLL-test.cs"
if ($LASTEXITCODE) { throw 'Build failed' }
Get-FileHash "$out\BO1-DLL-test-installer.exe" | Select-Object Hash
