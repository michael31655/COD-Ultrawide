# Exercise the single-offset build on a disposable copy of the supplied original.
param([Parameter(Mandatory=$true)][string]$OriginalFile, [switch]$UseRelease)
$ErrorActionPreference = 'Stop'
& (Join-Path $PSScriptRoot 'test.ps1') -BO1 -OriginalFile $OriginalFile -UseRelease:$UseRelease
