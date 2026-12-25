# Builds the United Offensive test installer. Not part of build.ps1 or release.ps1 in the project root.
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
    '            if (Game.Outdated && !Game.RestoreOnly) { apply.Enabled = true; apply.BackColor = Lime; }
            apply.Text = !installed ? "Install mod" : Game.Outdated ? "Update mod" : list.SelectedIndex == current ? "Installed" : "Change preset";'),
  @('        restore.Click += delegate { RunChange(-1); };', '        restore.Click += delegate { RunChange(-1); };
        LinkLabel copy = new LinkLabel { Text = "Copy launch options", LinkColor = Lime, ActiveLinkColor = Color.White, BackColor = Color.Transparent,
            Font = new Font("Segoe UI", 14, FontStyle.Regular, GraphicsUnit.Pixel), TextAlign = ContentAlignment.MiddleRight };
        copy.SetBounds(330, 223, 184, 25);
        copy.LinkClicked += delegate {
            if (list.SelectedIndex < 0) return;
            try { Clipboard.SetText(Game.LaunchOptions(list.SelectedIndex)); copy.Text = "Copied"; }
            catch (System.Runtime.InteropServices.ExternalException) { copy.Text = "Copy failed, try again"; }
        };
        list.SelectedIndexChanged += delegate { copy.Text = "Copy launch options"; };
        Controls.Add(copy); copy.BringToFront();'),
  @('Text = "Advanced Warfare Ultrawide";', 'Text = "United Offensive Ultrawide - TEST BUILD";'),
  @('"ADVANCED WARFARE   /   2014     \u2022     CAMPAIGN"', '"UNITED OFFENSIVE   /   2004     \u2022     CAMPAIGN     \u2022     TEST BUILD"'),
  @('            backupStatus.ForeColor = current >= 0 ? Lime : Color.White;
            backupStatus.Text = current >= 0
                ? "Mod installed    /    hid.dll" : "Mod not installed    /    s1_sp64_ship.exe is never changed";
            state.Text = current >= 0 ? "Mod ratio    /    " + Game.Choices[current] : "Game ratio    /    Not changed";',
    '            backupStatus.Text = saved ? "Originals saved and verified    /    .bak" : "Original files are saved as .bak on install";
            state.Text = current >= 0 ? "Installed    /    " + Game.Choices[current] : "Not installed    /    Original game files";'),
  @('"The game EXE has changed since this mod was made, so the mod does nothing. Click Remove mod."', '"One game file is missing or not the version this was made for. Click Remove mod."'),
  @('                    ? "Keep the in-game aspect ratio on Auto. Close the game before changing or removing the mod. Remove the mod before playing multiplayer."
                    : "Install adds one file, hid.dll, to this folder. Keep the in-game aspect ratio on Auto. Remove the mod before playing multiplayer.");',
    '                    ? Game.Outdated ? "The installed files are incomplete, damaged or from another test build. Click Update mod."
                        : "Installed. Steam launch options must be: " + Game.LaunchOptions(current)
                    : "Install changes uo_cgamex86.dll and uo_uix86.dll and saves the originals. CoDUOSP.exe and multiplayer are not touched. Pick your exact resolution above.");'),
  @('backupStatus.Text = "Mod file    /    hid.dll"', 'backupStatus.Text = "Game files    /    uo_cgamex86.dll, uo_uix86.dll"'),
  @('"Mod removed. The game is back to how it was. You can delete COD-Ultrawide-AW.log too."', '"Mod removed and the original files verified. Also clear the Steam launch options and pick a normal video mode in the game."'),
  @('"Mod installed. Start the campaign from Steam and keep the aspect ratio on Auto. To undo, close the game and click Remove mod."', '"Mod installed. Now set these Steam launch options: " + Game.LaunchOptions(selection)')
)
foreach ($e in $edits) {
  $old = $e[0].Replace("`r`n", "`n"); $new = $e[1].Replace("`r`n", "`n")
  if (($menu.Length - $menu.Replace($old, '').Length) -ne $old.Length) { throw "Menu text not found exactly once: $old" }
  $menu = $menu.Replace($old, $new)
}
$generated = Join-Path $out 'Menu.generated.cs'
[IO.File]::WriteAllText($generated, $menu, (New-Object Text.UTF8Encoding $true))
& C:\Windows\Microsoft.NET\Framework64\v4.0.30319\csc.exe /nologo /codepage:65001 /target:winexe /platform:x64 /optimize+ /define:AW `
  "/resource:$PSScriptRoot\mod\uo_cgamex86.patch,uo_cgamex86.patch" "/resource:$PSScriptRoot\mod\uo_uix86.patch,uo_uix86.patch" "/out:$out\UO-test-installer.exe" $generated "$PSScriptRoot\UO-test.cs"
if ($LASTEXITCODE) { throw 'Build failed' }
Get-FileHash "$out\UO-test-installer.exe" | Select-Object Hash
