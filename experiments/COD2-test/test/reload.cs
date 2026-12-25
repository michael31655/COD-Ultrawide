// Does the renderer come back to the same address on a video restart? A 32-bit process maps the original and the
// patched copy the way Windows does for the game, with the game's usual address occupied by a 200 MB block, and
// unloads and reloads each five times with new memory requested in between. No code in the DLL runs: it is mapped
// and relocated only. Usage: reload.exe <original DLL> <patched copy>     Compile: csc /platform:x86 reload.cs
using System;
using System.Collections.Generic;
using System.ComponentModel;
using System.IO;
using System.Runtime.InteropServices;

static class Reload
{
    [DllImport("kernel32", SetLastError = true, CharSet = CharSet.Unicode)] static extern IntPtr LoadLibraryExW(string file, IntPtr zero, uint flags);
    [DllImport("kernel32", SetLastError = true)] static extern bool FreeLibrary(IntPtr module);
    [DllImport("kernel32", SetLastError = true)] static extern IntPtr VirtualAlloc(IntPtr at, UIntPtr size, uint type, uint protect);
    [DllImport("kernel32")] static extern uint SetErrorMode(uint mode);
    const int Size = 0x763000, Sections = 0x74B000, Aspect = 0x116F4, Detail = 0x19BF90, Header = 0x154;
    static int count, fail;
    static void Check(string name, bool ok) { count++; if (!ok) fail++; Console.WriteLine((ok ? "ok    " : "FAIL  ") + name); }

    static IntPtr Map(string file)
    {
        IntPtr m = LoadLibraryExW(file, IntPtr.Zero, 1); // DONT_RESOLVE_DLL_REFERENCES
        if (m == IntPtr.Zero) throw new Win32Exception();
        return m;
    }
    static List<uint> Cycle(string file)
    {
        List<uint> seen = new List<uint>();
        for (int i = 0; i < 5; i++)
        {
            IntPtr m = Map(file); seen.Add((uint)m.ToInt32());
            if (!FreeLibrary(m)) throw new Win32Exception();
            // Something else takes memory while the renderer is gone, as the game's other parts do.
            if (VirtualAlloc(IntPtr.Zero, (UIntPtr)0x800000, 0x2000, 1) == IntPtr.Zero) throw new Win32Exception();
        }
        return seen;
    }
    static string Text(List<uint> list) { return string.Join(" ", list.ConvertAll(x => "0x" + x.ToString("X8")).ToArray()); }
    static byte[] Image(IntPtr m) { byte[] b = new byte[Sections]; Marshal.Copy(m, b, 0, b.Length); return b; }

    static int Main(string[] a)
    {
        SetErrorMode(0x8007);
        if (IntPtr.Size != 4) { Console.WriteLine("Build with /platform:x86"); return 2; }
        for (uint at = 0x0C000000; at < 0x18800000; at += 0x10000) VirtualAlloc((IntPtr)(int)at, (UIntPtr)0x10000, 0x2000, 1);
        List<uint> stock = Cycle(a[0]), patched = Cycle(a[1]);
        Check("original moves: " + Text(stock), new HashSet<uint>(stock).Count > 1);
        Check("patched stays: " + Text(patched), patched.TrueForAll(x => x == 0x40000000));

        // What the game sees at 0x40000000 must equal what Windows itself makes of the original there.
        IntPtr p = Map(a[1]), s = Map(a[0]);
        byte[] was = Image(s), now = Image(p); uint delta = 0x40000000 - (uint)s.ToInt32();
        byte[] file = File.ReadAllBytes(a[0]); int table = 0x1AC000, end = table + 0x13694, places = 0;
        while (table < end)
        {
            int page = BitConverter.ToInt32(file, table), length = BitConverter.ToInt32(file, table + 4);
            for (int i = table + 8; i < table + length; i += 2)
            {
                int v = BitConverter.ToUInt16(file, i); if (v >> 12 != 3) continue;
                int at = page + (v & 0xFFF); places++;
                BitConverter.GetBytes(BitConverter.ToUInt32(was, at) + delta).CopyTo(was, at);
            }
            table += length;
        }
        // Windows puts a new random number in the DLL's stack-check cookie at every load. The load config says where.
        int cookie = BitConverter.ToInt32(file, 0x19C8D0 + 0x3C) - 0x10000000;
        Check("stack-check cookie at 0x" + cookie.ToString("X") + ", stock value 0xBB40E64E in the file", BitConverter.ToUInt32(file, cookie) == 0xBB40E64E);
        int other = 0;
        for (int i = 0; i < was.Length; i++)
            if (was[i] != now[i] && !(i >= Aspect && i < Aspect + 4) && !(i >= Detail && i < Detail + 8) && !(i >= Header && i < Header + 4) && !(i >= cookie && i < cookie + 4)) other++;
        Check("same image as Windows' own relocation (" + places + " places), apart from the two numbers and that cookie. Other differences: " + other, other == 0);

        // The limit of the fix: if the new address is taken, Windows still loads the file, elsewhere, as it does now.
        FreeLibrary(p); FreeLibrary(s);
        VirtualAlloc((IntPtr)0x40000000, (UIntPtr)0x10000, 0x2000, 1);
        IntPtr q = Map(a[1]); Check("address taken: still loads, at 0x" + q.ToInt32().ToString("X8"), (uint)q.ToInt32() != 0x40000000);
        Console.WriteLine(count + " checks, " + fail + " failed");
        return fail == 0 ? 0 : 1;
    }
}
