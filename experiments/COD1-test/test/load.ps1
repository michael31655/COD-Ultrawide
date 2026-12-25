# Lets Windows itself load the patched DLLs in a hidden 32-bit PowerShell. Usage: load.ps1 <folder with *.patched.dll and *.sym>
param([Parameter(Mandatory)][string]$Dir)
if ([IntPtr]::Size -ne 4) { throw 'Run with the 32-bit PowerShell in SysWOW64' }
Add-Type -Namespace N -Name K -MemberDefinition '[DllImport("kernel32", SetLastError=true, CharSet=CharSet.Unicode)] public static extern IntPtr LoadLibraryEx(string f, IntPtr z, uint x); [DllImport("kernel32")] public static extern IntPtr GetProcAddress(IntPtr m, string n); [DllImport("kernel32")] public static extern IntPtr VirtualAlloc(IntPtr a, IntPtr s, uint t, uint p); [DllImport("kernel32")] public static extern bool FreeLibrary(IntPtr m);'
$fail = 0; $count = 0
foreach ($t in @(@('cgamex86', 0x30000000, 0x300657e8), @('uix86', 0x40000000, 0x40034030))) {
  $sym = @{}; Get-Content "$Dir\$($t[0]).sym" | ForEach-Object { $p = $_ -split ' '; $sym[$p[0]] = [Convert]::ToInt64($p[1], 16) }
  foreach ($blocked in $false, $true) {
    if ($blocked) { [N.K]::VirtualAlloc([IntPtr]$t[1], [IntPtr]65536, 0x2000, 1) | Out-Null }   # take the usual address, so Windows must move the DLL
    $m = [N.K]::LoadLibraryEx("$Dir\$($t[0]).patched.dll", [IntPtr]::Zero, 0); $e = [Runtime.InteropServices.Marshal]::GetLastWin32Error(); $b = $m.ToInt64()
    $ptr = if ($b) { [Runtime.InteropServices.Marshal]::ReadInt32([IntPtr]($b + $t[2] - $t[1])) } else { 0 }
    $ok = $b -ne 0 -and ($b -ne $t[1]) -eq $blocked -and $ptr -eq ($b + $sym['hook_sys'] - $t[1]) -and [N.K]::GetProcAddress($m, 'dllEntry') -ne [IntPtr]::Zero -and [N.K]::GetProcAddress($m, 'vmMain') -ne [IntPtr]::Zero
    $count++; if (!$ok) { $fail++ }; '{0}  {1} loaded at {2:x} (error {3})' -f $(if ($ok) { 'ok  ' } else { 'FAIL' }), $t[0], $b, $(if ($b) { 0 } else { $e })
    if ($b) { [N.K]::FreeLibrary($m) | Out-Null } } }
"$count checks, $fail failed"; if ($fail) { exit 1 }
