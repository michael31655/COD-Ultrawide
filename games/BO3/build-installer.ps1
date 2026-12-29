param([switch]$Test)
$ErrorActionPreference = 'Stop'
& "$(Split-Path (Split-Path $PSScriptRoot))\build.ps1" -Game BO3 -PrivateTest:$Test
