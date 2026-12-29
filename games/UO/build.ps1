# Builds the United Offensive installer. Not part of build.ps1 or release.ps1 in the project root.
# -Stock <folder with the original uo_cgamex86.dll and uo_uix86.dll> also rebuilds the patch data (needs Python and MSYS2 GCC).
param([string]$Stock, [string]$Gcc = 'C:\msys64\mingw64\bin')
$ErrorActionPreference = 'Stop'
$root = Split-Path (Split-Path $PSScriptRoot)
$out = Join-Path $PSScriptRoot 'bin'
New-Item -ItemType Directory -Force $out | Out-Null
if ($Stock) {
  $work = Join-Path ([IO.Path]::GetTempPath()) ('uo-' + [guid]::NewGuid().ToString('N'))
  python "$PSScriptRoot\mod\build.py" $Stock $Gcc $work
  if ($LASTEXITCODE) { throw 'Patch data failed' }
  Remove-Item -Recurse -Force $work   # it held patched DLLs, and those contain game code
}
# Use the shared menu in its mod-file form with this build's wording. The shared file is not changed.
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
  @('            if (Game.OldPatch) { apply.Enabled = true; apply.BackColor = Lime; }
            apply.Text = !installed ? "Install mod" : list.SelectedIndex == current ? "Installed" : "Change ratio";',
    '            borderless.Enabled = list.Enabled;
            bool other = borderless.Checked != Game.Borderless && installed;
            if ((Game.Outdated || Game.SettingsChanged || other) && !Game.RestoreOnly && installed) { apply.Enabled = true; apply.BackColor = Lime; }
            apply.Text = !installed ? "Install mod" : Game.Outdated ? "Update mod" : list.SelectedIndex != current || other ? "Change preset" : Game.SettingsChanged ? "Set size again" : "Installed";'),
  @('        restore.Click += delegate { RunChange(-1); };', '        restore.Click += delegate { RunChange(-1); };
        borderless.Text = "Borderless window"; borderless.ForeColor = Color.White; borderless.BackColor = Color.Transparent;
        borderless.Font = new Font("Segoe UI", 14, FontStyle.Regular, GraphicsUnit.Pixel);
        borderless.SetBounds(358, 225, 160, 23);
        borderless.CheckedChanged += delegate { RefreshButtons(); };
        Controls.Add(borderless); borderless.BringToFront();'),
  @('    readonly Button apply, restore;', '    readonly Button apply, restore;
    readonly CheckBox borderless = new CheckBox();'),
  @('            Game.Change(current, selection);', '            Game.Change(current, selection, borderless.Checked);'),
  @('            list.SelectedIndex = current >= 0 ? current : Game.Preferred();', '            list.SelectedIndex = current >= 0 ? current : Game.Preferred();
            borderless.Checked = Game.Borderless;'),
  @('Text = "Advanced Warfare Ultrawide";', 'Text = "United Offensive Ultrawide";'),
  @('"ADVANCED WARFARE   /   2014     \u2022     CAMPAIGN"', '"UNITED OFFENSIVE   /   2004     \u2022     CAMPAIGN"'),
  @('            backupStatus.ForeColor = current >= 0 ? Lime : Color.White;
            backupStatus.Text = current >= 0
                ? "Mod installed    /    hid.dll" : "Mod not installed    /    s1_sp64_ship.exe is never changed";
            state.Text = current >= 0 ? "Mod ratio    /    " + Game.Choices[current] : "Game ratio    /    Not changed";',
    '            backupStatus.Text = saved ? "Originals saved and verified    /    .bak" : "Original files are saved as .bak on install";
            state.Text = current >= 0 ? "Installed    /    " + Game.Choices[current] : "Not installed    /    Original game files";'),
  @('"The game EXE has changed since this mod was made, so the mod does nothing. Click Remove mod."', '"One game file is missing or not the version this was made for. Click Remove mod."'),
  @('                    ? "Keep the in-game aspect ratio on Auto. Close the game before changing or removing the mod. Remove the mod before playing multiplayer."
                    : "Install adds one file, hid.dll, to this folder. Keep the in-game aspect ratio on Auto. Remove the mod before playing multiplayer.");',
    '                    ? Game.Outdated ? "The installed files are from another version, incomplete or damaged. Click Update mod."
                        : Game.SettingsChanged ? "The game is now set to another size or window mode. That is fine if you chose it. To go back, click Set size again."
                        : "Ready: " + Game.Size(current) + (Game.Borderless ? ", borderless window" : ", fullscreen") + ". Start the game normally. There is nothing to set in the game or in Steam."
                    : "Installs the HUD and view fix (uo_cgamex86.dll, uo_uix86.dll), sets the resolution in uo\\uoconfig.cfg and turns off Windows display scaling for CoDUOSP.exe if it is in use. Old files and settings are saved.");'),
  @('backupStatus.Text = "Mod file    /    hid.dll"', 'backupStatus.Text = "Game files    /    uo_cgamex86.dll, uo_uix86.dll"'),
  @('"Mod removed. The game is back to how it was. You can delete COD-Ultrawide-AW.log too."', '"Mod removed. The original files and your former video settings are back. Key binds and other settings were kept."'),
  @('"Mod installed. Start the campaign from Steam and keep the aspect ratio on Auto. To undo, close the game and click Remove mod."', '"Mod installed: " + Game.Size(selection) + (borderless.Checked ? ", borderless window" : ", fullscreen") + ". Start the game normally from Steam." + (Game.ConfigExists ? "" : " The first start restarts the picture once.")')
)
foreach ($e in $edits) {
  $old = $e[0].Replace("`r`n", "`n"); $new = $e[1].Replace("`r`n", "`n")
  if (($menu.Length - $menu.Replace($old, '').Length) -ne $old.Length) { throw "Menu text not found exactly once: $old" }
  $menu = $menu.Replace($old, $new)
}
$generated = Join-Path $out 'Menu.generated.cs'
[IO.File]::WriteAllText($generated, $menu, (New-Object Text.UTF8Encoding $true))
& C:\Windows\Microsoft.NET\Framework64\v4.0.30319\csc.exe /nologo /codepage:65001 /target:winexe /platform:x64 /optimize+ /define:AW `
  "/resource:$PSScriptRoot\mod\uo_cgamex86.patch,uo_cgamex86.patch" "/resource:$PSScriptRoot\mod\uo_uix86.patch,uo_uix86.patch" "/out:$out\UO-Ultrawide-patcher.exe" $generated "$PSScriptRoot\UO-Ultrawide.cs" "$PSScriptRoot\Settings.cs" "$PSScriptRoot\Sizes.cs"
if ($LASTEXITCODE) { throw 'Build failed' }
Get-FileHash "$out\UO-Ultrawide-patcher.exe" | Select-Object Hash
