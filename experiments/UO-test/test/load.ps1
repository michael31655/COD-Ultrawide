# Lets Windows itself load both patched DLLs, each at its usual address and at another one, and sends two engine
# calls through them. Starts no game program. Usage, in the 32-bit PowerShell in SysWOW64: load.ps1 -Dir <folder with the patched DLLs>
param([Parameter(Mandatory)][string]$Dir)
$ErrorActionPreference = 'Stop'
if ([IntPtr]::Size -ne 4) { throw 'Run with the 32-bit PowerShell in SysWOW64' }
$Dir = (Resolve-Path $Dir).Path
Add-Type -TypeDefinition @'
using System; using System.Runtime.InteropServices;
public static class Load {
    [DllImport("kernel32", SetLastError=true, CharSet=CharSet.Unicode)] static extern IntPtr LoadLibrary(string f);
    [DllImport("kernel32")] static extern IntPtr GetProcAddress(IntPtr m, string n);
    [DllImport("kernel32")] static extern IntPtr VirtualAlloc(IntPtr a, IntPtr s, uint t, uint p);
    [DllImport("kernel32")] static extern bool FreeLibrary(IntPtr m);
    [UnmanagedFunctionPointer(CallingConvention.Cdecl)] delegate int Engine(int n, int a, int b, int c, int d, int e, int f, int g, int h, int i);
    [UnmanagedFunctionPointer(CallingConvention.Cdecl)] delegate void Entry(IntPtr engine);
    static int Bits(float f) { return BitConverter.ToInt32(BitConverter.GetBytes(f), 0); }
    static float Real(int i) { return BitConverter.ToSingle(BitConverter.GetBytes(i), 0); }
    public static string Run(string file, int usual, int pointer, int config, int picture, bool take) {
        if (take) VirtualAlloc((IntPtr)usual, (IntPtr)65536, 0x2000, 1);
        IntPtr m = LoadLibrary(file);
        if (m == IntPtr.Zero) return "FAIL  not loaded, error " + Marshal.GetLastWin32Error();
        float[] got = new float[4];
        Engine engine = delegate(int n, int a, int b, int c, int d, int e, int f, int g, int h, int i) {
            if (n == config) { Marshal.WriteInt32((IntPtr)a, 0x84, 5120); Marshal.WriteInt32((IntPtr)a, 0x88, 1440); return 77; }
            if (n == picture) got = new[] { Real(a), Real(b), Real(c), Real(d) };
            return 99; };
        ((Entry)Marshal.GetDelegateForFunctionPointer(GetProcAddress(m, "dllEntry"), typeof(Entry)))(Marshal.GetFunctionPointerForDelegate(engine));
        Engine sys = (Engine)Marshal.GetDelegateForFunctionPointer(Marshal.ReadIntPtr(m, pointer - usual), typeof(Engine));
        IntPtr info = Marshal.AllocHGlobal(0x4000);
        int r1 = sys(config, (int)info, 0, 0, 0, 0, 0, 0, 0, 0);
        int r2 = sys(picture, Bits(2400), Bits(975), Bits(320), Bits(120), 0, 0, Bits(1), Bits(1), 7);
        bool ok = r1 == 77 && r2 == 99 && got[0] == 2500 && got[1] == 975 && got[2] == 120 && got[3] == 120 && ((int)m != usual) == take;
        GC.KeepAlive(engine); FreeLibrary(m);
        return (ok ? "ok    " : "FAIL  ") + "loaded at " + ((int)m).ToString("X8") + ", a 40x40 item is drawn at " + got[0] + "," + got[1] + " with size " + got[2] + "x" + got[3];
    }
}
'@
$bad = 0
foreach ($t in @('uo_cgamex86.dll', 0x30000000, 0x3006E980, 0x50, 0x4B), @('uo_uix86.dll', 0x40000000, 0x4003AA58, 0x33, 0x23)) {
  foreach ($take in $false, $true) {
    $r = [Load]::Run("$Dir\$($t[0])", $t[1], $t[2], $t[3], $t[4], $take); if ($r -notlike 'ok*') { $bad++ }; "$($t[0]): $r" } }
"4 checks, $bad failed"; if ($bad) { exit 1 }
