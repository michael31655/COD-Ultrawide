param(
    [ValidateSet('COD1','UO','COD2','COD4','WaW','MW2','BO1','MW3','BO2','Ghosts','AW','BO3','IW')]
    [string[]]$Game = @('COD1','UO','COD2','COD4','WaW','MW2','BO1','MW3','BO2','Ghosts','AW','BO3','IW'),
    [switch]$FovTest,
    [switch]$PrivateTest,
    [string]$Out = (Join-Path $PSScriptRoot 'bin')
)
$ErrorActionPreference = 'Stop'
$compiler = Join-Path $env:WINDIR 'Microsoft.NET\Framework64\v4.0.30319\csc.exe'
if (!(Test-Path -LiteralPath $compiler)) { throw 'Install .NET Framework 4.x on 64-bit Windows.' }
$window = 'Running','Presets','Title','Theme','FovSlider','Menu'
$games = @{
    COD1   = @{ Define = 'SIZES'; Shared = 'ConfigTitle'; Own = 'Settings','Sizes'; Data = @{ 'cgamex86.patch' = 'mod\cgamex86.patch'; 'uix86.patch' = 'mod\uix86.patch' } }
    UO     = @{ Define = 'SIZES'; Shared = 'ConfigTitle'; Own = 'Settings','Sizes'; Data = @{ 'uo_cgamex86.patch' = 'mod\uo_cgamex86.patch'; 'uo_uix86.patch' = 'mod\uo_uix86.patch' } }
    COD2   = @{ Define = 'SIZES','FOV'; Shared = 'Backup'; Own = 'Settings','Sizes','Fov' }
    COD4   = @{ Define = 'FOV'; Shared = 'Backup','Scanner','MovieFile','ModFov','ModFovTitle'; Data = @{ 'movies.dll' = 'movies\ddraw.dll' } }
    WaW    = @{ Define = 'FOV'; Shared = 'Backup','Scanner','RatioFile','ModFov','ModFovTitle'; Data = @{ 'ratio.dll' = 'ratio\faultrep.dll' } }
    MW2    = @{ Shared = 'Backup','SingleOffset','Movies','ExeFov','ExeTitle'; Own = @('Fov'); FovTest = $true }
    BO1    = @{ Shared = 'ModFov','ModFovTitle'; Data = @{ 'ratio.dll' = 'ratio\xinput1_3.dll' }; FovTest = $true }
    MW3    = @{ Shared = 'Backup','Movies','ExeFov','ExeTitle'; Own = @('Fov'); FovTest = $true }
    BO2    = @{ Data = @{ 'mod.dll' = 'mod\faultrep.dll' } }
    Ghosts = @{ Shared = 'Backup','SingleOffset','MovieFile','ModFov','ModFovTitle'; Data = @{ 'movies.dll' = 'movies\hid.dll' }; FovTest = $true }
    AW     = @{ Shared = 'RatioFile','ModFov','ModFovTitle'; Own = @('HighVram'); Data = @{ 'ratio.dll' = 'ratio\hid.dll' }; FovTest = $true }
    BO3    = @{ Define = 'AUTO'; Data = @{ 'mod.dll' = 'bin\d3d11.dll' } }
    IW     = @{ Define = 'AUTO'; Data = @{ 'mod.dll' = 'mod\dsound.dll' } }
}
foreach ($id in $Game) {
    $g = $games[$id]; $base = Join-Path $PSScriptRoot "games\$id"; $shared = Join-Path $PSScriptRoot 'shared'
    if ($FovTest -and !$g.FovTest) { throw "$id has no FOV test build." }
    if ($PrivateTest -and $id -ne 'BO3') { throw 'Only BO3 has a private test build.' }
    $define = @($id.ToUpperInvariant()) + @($g.Define | Where-Object { $_ })
    $folder = Join-Path $Out $id; $name = "$id-Ultrawide-patcher.exe"
    if ($FovTest) { $define += 'FOVTEST'; $folder = Join-Path $folder 'fov-test'; $name = "$id-Ultrawide-FOV-test.exe" }
    if ($PrivateTest) { $define += 'PRIVATETEST'; $folder = Join-Path $folder 'private-test'; $name = "$id-PRIVATE-TEST-patcher.exe" }
    $sources = @(@($window) + @($g.Shared) | Where-Object { $_ } | ForEach-Object { Join-Path $shared "$_.cs" })
    $sources += @(@("$id-Ultrawide", 'Title') + @($g.Own) | Where-Object { $_ } | ForEach-Object { Join-Path $base "$_.cs" })
    $data = @(if ($g.Data) { foreach ($entry in $g.Data.GetEnumerator()) {
        $file = Join-Path $base $entry.Value
        if ($FovTest) { $file = Join-Path (Join-Path (Split-Path $file) 'fov') (Split-Path $file -Leaf) }
        if ($PrivateTest) { $file = Join-Path $base 'bin\clips\d3d11.dll' }
        if (!(Test-Path -LiteralPath $file)) { throw "$file is missing. Build the mod file first." }
        "/resource:$file,$($entry.Key)" } })
    [void][IO.Directory]::CreateDirectory($folder)
    $target = Join-Path $folder $name
    & $compiler /nologo /codepage:65001 /target:winexe /platform:x64 /optimize+ /warnaserror+ /r:System.Core.dll "/win32manifest:$shared\installer.manifest" "/define:$($define -join ';')" "/out:$target" @data @sources
    if ($LASTEXITCODE -ne 0) { throw "$id compilation failed." }
    Get-FileHash -LiteralPath $target
}
