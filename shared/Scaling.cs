using System;
using System.IO;
using System.Runtime.InteropServices;
using System.Text.RegularExpressions;
using Microsoft.Win32;

internal static class Scaling
{
    const string LayersKey = @"Software\Microsoft\Windows NT\CurrentVersion\AppCompatFlags\Layers", Flag = "HIGHDPIAWARE";
#if MW2
    static readonly string Program = "iw4sp.exe";
#elif MW3
    static readonly string Program = "iw5sp.exe";
#elif GHOSTS
    static readonly string Program = "iw6sp64_ship.exe";
#elif AW
    static readonly string Program = "s1_sp64_ship.exe";
#elif COD2
    static readonly string Program = "CoD2SP_s.exe";
#else
    static readonly string Program = null;
#endif
    static readonly string Exe = Program == null ? null : Path.Combine(Path.GetDirectoryName(typeof(Scaling).Assembly.Location), Program);

    [DllImport("user32")] static extern IntPtr GetDC(IntPtr window);
    [DllImport("user32")] static extern int ReleaseDC(IntPtr window, IntPtr dc);
    [DllImport("gdi32")] static extern int GetDeviceCaps(IntPtr dc, int index);

    internal static Func<bool> InUse = delegate
    {
        IntPtr dc = GetDC(IntPtr.Zero);
        int real = GetDeviceCaps(dc, 118), seen = GetDeviceCaps(dc, 8) * 96 / GetDeviceCaps(dc, 88);
        ReleaseDC(IntPtr.Zero, dc);
        return seen != 0 && seen != real;
    };
    internal static Func<string, string> ReadLayer = delegate(string exe)
    {
        using (RegistryKey key = Registry.CurrentUser.OpenSubKey(LayersKey)) return key == null ? null : key.GetValue(exe) as string;
    };
    internal static Action<string, string> WriteLayer = delegate(string exe, string value)
    {
        using (RegistryKey key = Registry.CurrentUser.CreateSubKey(LayersKey))
            if (value == null) key.DeleteValue(exe, false); else key.SetValue(exe, value, RegistryValueKind.String);
    };

    static bool HasFlag(string layer) { return layer != null && Array.IndexOf(layer.ToUpperInvariant().Split(' '), Flag) >= 0; }

    internal static bool ToDo { get { return Exe != null && InUse() && !HasFlag(ReadLayer(Exe)); } }

    internal static string Now { get { return Exe == null ? null : ReadLayer(Exe); } }

    internal static string Wanted
    {
        get
        {
            string now = Now;
            return (string.IsNullOrEmpty(now) ? "~" : Regex.Replace(now, @" (DPIUNAWARE|GDIDPISCALING)\b", "", RegexOptions.IgnoreCase)) + " " + Flag;
        }
    }

    internal static void Set(string value) { WriteLayer(Exe, value); }

    internal static void PutBack(string was, string ours)
    {
        if (Exe == null) return;
        string now = Now;
        if (now == ours) { Set(was); return; }
        if (!HasFlag(now)) return;
        string rest = Regex.Replace(now, " ?" + Flag + @"\b", "", RegexOptions.IgnoreCase).Trim();
        Set(rest.Length == 0 || rest == "~" ? null : rest);
    }

    internal const string Done = " Windows display scaling is now off for this game.";
}
