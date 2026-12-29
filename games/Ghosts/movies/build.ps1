param([string]$Out)
$ErrorActionPreference = 'Stop'
if (!$Out) { $Out = Join-Path $PSScriptRoot 'hid.dll' }
& rustc (Join-Path $PSScriptRoot 'hid.rs') --remap-path-prefix "$PSScriptRoot=." --edition 2024 --crate-name hid --crate-type cdylib --target x86_64-pc-windows-msvc `
    -C opt-level=s -C panic=abort -C debuginfo=0 -C linker=rust-lld -C link-arg=/ENTRY:DllEntry -C link-arg=/NODEFAULTLIB `
    -C link-arg=/DYNAMICBASE -C link-arg=/NXCOMPAT -C link-arg=/BREPRO -C link-arg=/DEBUG:NONE -o $Out
if ($LASTEXITCODE -ne 0) { throw 'hid.dll compilation failed.' }
Get-FileHash -LiteralPath $Out
