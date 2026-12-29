$ErrorActionPreference = 'Stop'
& "$(Split-Path (Split-Path $PSScriptRoot))\build.ps1" -Game COD2
