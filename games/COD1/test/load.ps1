# Lets Windows load the changed DLLs into a small 32-bit test program and checks loading, the Video Mode list and the log.
# Starts no game program. Usage: load.ps1 -Dir <folder with the changed DLLs> -Stock <folder with the original DLLs>
#   -Menu <ui/options_graphics.menu from the game> -Work <empty scratch folder>
param([Parameter(Mandatory)][string]$Dir, [Parameter(Mandatory)][string]$Stock, [Parameter(Mandatory)][string]$Menu, [Parameter(Mandatory)][string]$Work)
$ErrorActionPreference = 'Stop'
New-Item -ItemType Directory -Force $Work | Out-Null
& C:\Windows\Microsoft.NET\Framework\v4.0.30319\csc.exe /nologo /platform:x86 "/out:$Work\host.exe" "$PSScriptRoot\host.cs"
if ($LASTEXITCODE) { throw 'Build failed' }
New-Item -ItemType Directory -Force "$Work\new" | Out-Null
foreach ($n in 'cgamex86', 'uix86') { Copy-Item "$Dir\$n.patched.dll" "$Work\new\$n.dll" }; $Dir = "$Work\new"
$bad = 0
foreach ($t in 'load', 'menu', 'log', 'start') { & "$Work\host.exe" $t (Resolve-Path $Dir).Path (Resolve-Path $Stock).Path (Resolve-Path $Menu).Path; if ($LASTEXITCODE) { $bad++ } }
if ($bad) { exit 1 }
