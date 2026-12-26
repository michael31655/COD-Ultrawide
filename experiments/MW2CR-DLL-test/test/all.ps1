# Runs every test. Builds first, then runs the parts at the same time, at low priority and without windows. Takes a little
# over two minutes, because two cases wait for the DLL to give up. -Fast leaves those out.
# Usage: all.ps1 [-Work <scratch folder>] [-Real <MW2CR.exe>] [-Fast]
# -Real also tests the finished installer in bin on a scratch copy of the real EXE. The EXE is only read, never started.
param([string]$Work = (Join-Path ([IO.Path]::GetTempPath()) 'mw2cr-dll-test'), [string]$Real, [switch]$Fast)
$ErrorActionPreference = 'Stop'
[Diagnostics.Process]::GetCurrentProcess().PriorityClass = 'BelowNormal'
& "$PSScriptRoot\prepare.ps1" -Work $Work | Out-Null
$parts = [ordered]@{ stand1 = 'run.ps1" -Brief -Cases n,a,z,d,w,l'; stand2 = 'run.ps1" -Brief -Cases c,b,h,x,i,o,p,e'; installer = 'installer.ps1"'; profiler = 'profiler.ps1"' }
$parts.graphics = 'run.ps1" -Brief -Cases g,k'
if (!$Fast) { $parts.never = 'run.ps1" -Brief -Cases u,t' }
if ($Real) {
    New-Item -ItemType Directory -Force "$Work\real" | Out-Null
    Copy-Item -LiteralPath $Real "$Work\real\MW2CR.exe" -Force
    $parts.real = "installer.ps1`" -Real `"$Work\real\MW2CR.exe`""
}
$jobs = foreach ($name in $parts.Keys) {
    # An encoded command, because -File passes a list of cases as one text.
    $command = "`$ProgressPreference = 'SilentlyContinue'; & `"$PSScriptRoot\$($parts[$name]) -Work `"$Work`"; exit `$LASTEXITCODE"
    $p = New-Object Diagnostics.ProcessStartInfo 'powershell.exe', ('-NoProfile -ExecutionPolicy Bypass -EncodedCommand ' + [Convert]::ToBase64String([Text.Encoding]::Unicode.GetBytes($command)))
    $p.UseShellExecute = $false; $p.CreateNoWindow = $true; $p.RedirectStandardOutput = $true; $p.RedirectStandardError = $true
    $run = [Diagnostics.Process]::Start($p)
    [pscustomobject]@{ Name = $name; Run = $run; Text = $run.StandardOutput.ReadToEndAsync(); Errors = $run.StandardError.ReadToEndAsync() }
}
$bad = 0
foreach ($j in $jobs) {
    $j.Run.WaitForExit(); "=== $($j.Name), exit $($j.Run.ExitCode)"; $j.Text.Result.TrimEnd()
    if ($j.Run.ExitCode) { $bad++; $j.Errors.Result }
}
if ($bad) { "$bad part(s) FAILED"; exit 1 }
'All parts passed. The game was not started. Results marked SYNTHETIC come from a made-up stand-in.'
