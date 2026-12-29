param([Parameter(Mandatory)][string]$Stock, [Parameter(Mandatory)][string]$Built, [Parameter(Mandatory)][string]$Work)
$ErrorActionPreference = 'Stop'
New-Item -ItemType Directory -Force "$Work\stock", "$Work\ours" | Out-Null
& C:\Windows\Microsoft.NET\Framework\v4.0.30319\csc.exe /nologo /platform:x86 "/out:$Work\view_standin.exe" "$PSScriptRoot\view.cs"
if ($LASTEXITCODE) { throw 'Build failed' }
Copy-Item "$Stock\uo_cgamex86.dll" "$Work\stock\uo_cgamex86.dll"
Copy-Item "$Built\uo_cgamex86.dll" "$Work\ours\uo_cgamex86.dll"
$bad = 0
foreach ($size in '1024 768', '1920 1080', '2560 1080', '3440 1440', '5120 1440', '7680 2160') {
  $w, $h = $size -split ' '
  foreach ($kind in 'stock', 'ours') { & "$Work\view_standin.exe" $kind "$Work\$kind\uo_cgamex86.dll" $w $h; if ($LASTEXITCODE) { $bad++ } }
}
if ($bad) { exit 1 }
