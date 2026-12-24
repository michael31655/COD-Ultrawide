# Build with the 64-bit .NET Framework compiler included on Windows.
$ErrorActionPreference = 'Stop'
$compiler = Join-Path $env:WINDIR 'Microsoft.NET\Framework64\v4.0.30319\csc.exe'
if (-not (Test-Path -LiteralPath $compiler -PathType Leaf)) {
    throw 'Install .NET Framework 4.x on 64-bit Windows to provide csc.exe.'
}
$source = Join-Path $PSScriptRoot 'MW2-Ultrawide.cs'
$bin = Join-Path $PSScriptRoot 'bin'
[void][IO.Directory]::CreateDirectory($bin)
$output = Join-Path $bin 'MW2-Ultrawide.exe'
& $compiler /nologo /codepage:65001 /target:winexe /platform:x64 /optimize+ "/out:$output" $source
if ($LASTEXITCODE -ne 0) { throw 'Compilation failed.' }
Get-FileHash -LiteralPath $output -Algorithm SHA256
$waw = Join-Path $PSScriptRoot 'WaW-Ultrawide.cs'
$output = Join-Path $bin 'WaW-Ultrawide-Experimental.exe'
& $compiler /nologo /codepage:65001 /target:winexe /platform:x64 /optimize+ /define:WAW "/out:$output" $source $waw
if ($LASTEXITCODE -ne 0) { throw 'World at War compilation failed.' }
Get-FileHash -LiteralPath $output -Algorithm SHA256
$mw3 = Join-Path $PSScriptRoot 'MW3-Ultrawide.cs'
$output = Join-Path $bin 'MW3-Ultrawide-Experimental.exe'
& $compiler /nologo /codepage:65001 /target:winexe /platform:x64 /optimize+ /define:MW3 "/out:$output" $source $mw3
if ($LASTEXITCODE -ne 0) { throw 'Modern Warfare 3 compilation failed.' }
Get-FileHash -LiteralPath $output -Algorithm SHA256
$cod4 = Join-Path $PSScriptRoot 'COD4-Ultrawide.cs'
$output = Join-Path $bin 'COD4-Ultrawide-Experimental.exe'
& $compiler /nologo /codepage:65001 /target:winexe /platform:x64 /optimize+ /define:COD4 "/out:$output" $source $waw $cod4
if ($LASTEXITCODE -ne 0) { throw 'Call of Duty 4 compilation failed.' }
Get-FileHash -LiteralPath $output -Algorithm SHA256
$bo1 = Join-Path $PSScriptRoot 'BO1-Ultrawide.cs'
$output = Join-Path $bin 'BO1-Ultrawide-Experimental.exe'
& $compiler /nologo /codepage:65001 /target:winexe /platform:x64 /optimize+ /define:BO1 "/out:$output" $source $bo1
if ($LASTEXITCODE -ne 0) { throw 'Black Ops compilation failed.' }
Get-FileHash -LiteralPath $output -Algorithm SHA256
$bo2 = Join-Path $PSScriptRoot 'BO2-Ultrawide.cs'
$output = Join-Path $bin 'BO2-Ultrawide-Experimental.exe'
& $compiler /nologo /codepage:65001 /target:winexe /platform:x64 /optimize+ /define:BO2 "/out:$output" $source $bo2
if ($LASTEXITCODE -ne 0) { throw 'Black Ops II compilation failed.' }
Get-FileHash -LiteralPath $output -Algorithm SHA256
$ghosts = Join-Path $PSScriptRoot 'Ghosts-Ultrawide.cs'
$output = Join-Path $bin 'Ghosts-Ultrawide-Experimental.exe'
& $compiler /nologo /codepage:65001 /target:winexe /platform:x64 /optimize+ /define:GHOSTS "/out:$output" $source $ghosts
if ($LASTEXITCODE -ne 0) { throw 'Ghosts compilation failed.' }
Get-FileHash -LiteralPath $output -Algorithm SHA256
