# Reuse the synthetic PE suite with COD4 markers and extra rejection tests.
param([switch]$UseRelease)
$ErrorActionPreference = 'Stop'
& (Join-Path $PSScriptRoot 'test-waw.ps1') -COD4 -UseRelease:$UseRelease
