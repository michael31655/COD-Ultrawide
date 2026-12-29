param([string]$Stock, [string]$Gcc = 'C:\msys64\mingw64\bin')
$ErrorActionPreference = 'Stop'
$root = Split-Path (Split-Path $PSScriptRoot)
if ($Stock) {
  $work = Join-Path ([IO.Path]::GetTempPath()) ('uo-' + [guid]::NewGuid().ToString('N'))
  python "$PSScriptRoot\mod\build.py" $Stock $Gcc $work
  if ($LASTEXITCODE) { throw 'Patch data failed' }
  Remove-Item -Recurse -Force $work
}
& "$root\build.ps1" -Game UO
