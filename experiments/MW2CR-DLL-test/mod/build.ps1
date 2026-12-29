param([string]$Out = (Join-Path $PSScriptRoot 'hid.dll'), [string]$GameProfile = (Join-Path $PSScriptRoot 'profile.rs'))
$ErrorActionPreference = 'Stop'
$env:MW2CR_PROFILE = (Resolve-Path -LiteralPath $GameProfile).ProviderPath
$folder = Split-Path $env:MW2CR_PROFILE
& rustc (Join-Path $PSScriptRoot 'hid.rs') --remap-path-prefix "$PSScriptRoot=." --remap-path-prefix "$folder=." --edition 2024 --crate-name hid --crate-type cdylib --target x86_64-pc-windows-msvc `
    -C opt-level=s -C panic=abort -C debuginfo=0 -C linker=rust-lld -C link-arg=/ENTRY:DllEntry -C link-arg=/NODEFAULTLIB `
    -C link-arg=/DYNAMICBASE -C link-arg=/NXCOMPAT -C link-arg=/BREPRO -C link-arg=/DEBUG:NONE -o $Out
if ($LASTEXITCODE -ne 0) { throw 'hid.dll compilation failed.' }
foreach ($extra in "$Out.lib", "$Out.exp") { if (Test-Path -LiteralPath $extra) { Remove-Item -LiteralPath $extra } }
Get-FileHash -LiteralPath $Out
