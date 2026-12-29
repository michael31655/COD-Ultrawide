# Rebuild dsound.dll with the Rust toolchain (x86_64-pc-windows-msvc). No Visual Studio or Windows SDK is needed.
param([string]$Out = (Join-Path $PSScriptRoot 'dsound.dll'))
$ErrorActionPreference = 'Stop'
# The game imports dsound.dll functions by number, so the numbers must match the Windows file.
$names = 'DirectSoundCreate','DirectSoundEnumerateA','DirectSoundEnumerateW','DllCanUnloadNow','DllGetClassObject','DirectSoundCaptureCreate',
    'DirectSoundCaptureEnumerateA','DirectSoundCaptureEnumerateW','GetDeviceID','DirectSoundFullDuplexCreate','DirectSoundCreate8','DirectSoundCaptureCreate8'
$exports = for ($i = 0; $i -lt $names.Count; $i++) { '-C'; "link-arg=/EXPORT:$($names[$i]),@$($i + 1)" }
& rustc (Join-Path $PSScriptRoot 'dsound.rs') --remap-path-prefix "$PSScriptRoot=." --edition 2024 --crate-name dsound --crate-type cdylib --target x86_64-pc-windows-msvc `
    -C opt-level=s -C panic=abort -C debuginfo=0 -C linker=rust-lld -C link-arg=/ENTRY:DllEntry -C link-arg=/NODEFAULTLIB `
    -C link-arg=/DYNAMICBASE -C link-arg=/NXCOMPAT -C link-arg=/BREPRO -C link-arg=/DEBUG:NONE @exports -o $Out
if ($LASTEXITCODE -ne 0) { throw 'dsound.dll compilation failed.' }
# rustc also leaves import and export library files. They are not needed.
foreach ($extra in "$Out.lib", "$Out.exp") { if (Test-Path -LiteralPath $extra) { Remove-Item -LiteralPath $extra } }
Get-FileHash -LiteralPath $Out
