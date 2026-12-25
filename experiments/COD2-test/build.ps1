# Builds the Call of Duty 2 test installer. Not part of build.ps1 or release.ps1 in the project root.
$ErrorActionPreference = 'Stop'
$root = Split-Path (Split-Path $PSScriptRoot)
$out = Join-Path $PSScriptRoot 'bin'
New-Item -ItemType Directory -Force $out | Out-Null
# Use the shared menu with this build's wording. The shared file is not changed.
$menu = [IO.File]::ReadAllText("$root\shared\Menu.cs").Replace("`r`n", "`n")
$edits = @(
  @('Text = "MW2 Ultrawide";', 'Text = "Call of Duty 2 Ultrawide - TEST BUILD";'),
  @('"MW2   /   2009     \u2022     SINGLE PLAYER"', '"CALL OF DUTY 2   /   2005     \u2022     CAMPAIGN     \u2022     TEST BUILD"'),
  @('"Your patch is active. Select another preset to switch ratios or restore the original file. Keep the in-game aspect ratio on Auto."',
    '"Patch active, not yet confirmed in game. Keep the in-game aspect ratio on Auto. Close the game before switching ratios or restoring."'),
  @('"Choose your in-game resolution above. Keep aspect ratio on Auto. Patching backs up iw4sp.exe and invalidates its digital signature until restored."',
    '"Changes one file, gfx_d3d_x86_s.dll, and backs it up first. The game EXE and multiplayer stay original. Keep the in-game aspect ratio on Auto."')
)
foreach ($e in $edits) {
  if (($menu.Length - $menu.Replace($e[0], '').Length) -ne $e[0].Length) { throw "Menu text not found exactly once: $($e[0])" }
  $menu = $menu.Replace($e[0], $e[1])
}
$generated = Join-Path $out 'Menu.generated.cs'
[IO.File]::WriteAllText($generated, $menu, (New-Object Text.UTF8Encoding $true))
& C:\Windows\Microsoft.NET\Framework64\v4.0.30319\csc.exe /nologo /codepage:65001 /target:winexe /platform:x64 /optimize+ /define:COD2TEST `
  "/out:$out\COD2-test-installer.exe" $generated "$root\shared\Backup.cs" "$PSScriptRoot\COD2-test.cs"
if ($LASTEXITCODE) { throw 'Build failed' }
Get-FileHash "$out\COD2-test-installer.exe" | Select-Object Hash
