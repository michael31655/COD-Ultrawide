# Build selected tools or the seven released ones built here. BO2 is the retired EXE patcher in experiments\BO2-EXE-patcher and builds only when named. The other six released ones have their own build script in games\<ID>. Outputs stay under bin until explicitly promoted.
param([ValidateSet('MW2','MW3','BO1','BO2','Ghosts','WaW','COD4','AW')][string[]]$Game = @('MW2','MW3','BO1','Ghosts','WaW','COD4','AW'))
$ErrorActionPreference = 'Stop'
$compiler = Join-Path $env:WINDIR 'Microsoft.NET\Framework64\v4.0.30319\csc.exe'
if (!(Test-Path -LiteralPath $compiler)) { throw 'Install .NET Framework 4.x on 64-bit Windows.' }
foreach ($id in $Game) {
    $source = if ($id -eq 'BO2') { 'experiments\BO2-EXE-patcher\BO2-Ultrawide.cs' } else { "games\$id\$id-Ultrawide.cs" }
    $bin = [IO.Directory]::CreateDirectory((Join-Path $PSScriptRoot "bin\$id")).FullName
    $output = Join-Path $bin "$id-Ultrawide-patcher.exe"
    $files = @('shared\Menu.cs',$source)
    if ($id -notin 'AW','BO1') { $files += 'shared\Backup.cs' }
    if ($id -in 'COD4','WaW') { $files += 'shared\Scanner.cs' }
    if ($id -eq 'COD4') { $files += 'shared\MovieFile.cs' }
    if ($id -in 'WaW','AW') { $files += 'shared\RatioFile.cs' }
    if ($id -notin 'COD4','WaW','MW3','AW','BO1') { $files += 'shared\SingleOffset.cs' }
    if ($id -in 'MW2','MW3') { $files += 'shared\Movies.cs' }
    $sources = $files | ForEach-Object { Join-Path $PSScriptRoot $_ }
    $symbol = $id.ToUpperInvariant()
    $extra = @()
    if ($id -eq 'COD4') { $extra += '/resource:' + (Join-Path $PSScriptRoot 'games\COD4\movies\ddraw.dll') + ',movies.dll' }
    if ($id -eq 'WaW') { $extra += '/resource:' + (Join-Path $PSScriptRoot 'games\WaW\ratio\faultrep.dll') + ',ratio.dll' }
    if ($id -eq 'AW') { $extra += '/resource:' + (Join-Path $PSScriptRoot 'games\AW\ratio\hid.dll') + ',ratio.dll' }
    if ($id -eq 'BO1') { $extra += '/resource:' + (Join-Path $PSScriptRoot 'games\BO1\ratio\xinput1_3.dll') + ',ratio.dll' }
    & $compiler /nologo /codepage:65001 /target:winexe /platform:x64 /optimize+ "/define:$symbol" "/out:$output" @extra @sources
    if ($LASTEXITCODE -ne 0) { throw "$id compilation failed." }
    Get-FileHash -LiteralPath $output
}
