param([string]$Stock)
$ErrorActionPreference = 'Stop'
$root = Split-Path (Split-Path $PSScriptRoot)
if ($Stock) {
  $work = Join-Path ([IO.Path]::GetTempPath()) ('cod1-' + [guid]::NewGuid().ToString('N'))
  python "$PSScriptRoot\mod\build.py" $Stock $work
  if ($LASTEXITCODE) { throw 'Patch data failed' }
  Copy-Item "$work\*.patch" "$PSScriptRoot\mod"
  Remove-Item -Recurse -Force $work
}
& "$root\build.ps1" -Game COD1
