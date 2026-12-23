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
