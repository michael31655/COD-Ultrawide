using System;
using System.Collections.Generic;
using System.ComponentModel;
using System.IO;
using System.Runtime.InteropServices;

static class View
{
    [DllImport("kernel32", SetLastError = true, CharSet = CharSet.Unicode)] static extern IntPtr LoadLibraryExW(string file, IntPtr zero, uint flags);
    [DllImport("kernel32", SetLastError = true)] static extern bool FreeLibrary(IntPtr module);
    [DllImport("kernel32", SetLastError = true)] static extern IntPtr VirtualAlloc(IntPtr at, UIntPtr size, uint type, uint protect);
    [DllImport("kernel32", SetLastError = true)] static extern bool VirtualProtect(IntPtr at, UIntPtr size, uint protect, out uint before);
    [DllImport("kernel32")] static extern uint SetErrorMode(uint mode);
    [UnmanagedFunctionPointer(CallingConvention.StdCall)] delegate void Section(IntPtr section);
    [UnmanagedFunctionPointer(CallingConvention.Cdecl)] delegate IntPtr GetRefApi(int version, IntPtr table);
    [UnmanagedFunctionPointer(CallingConvention.Cdecl)] delegate IntPtr Find(IntPtr name);
    [UnmanagedFunctionPointer(CallingConvention.Cdecl)] delegate void Store(IntPtr setting, float value);
    [UnmanagedFunctionPointer(CallingConvention.Cdecl)] delegate void Scene(IntPtr view);
    [UnmanagedFunctionPointer(CallingConvention.Cdecl)] delegate void Other();

    const int World = 0x1D1B9C, Refused = 0x74AFF0, Imports = 0x10C0E0;
    static int count, fail, finds, stores, others;
    static float last;
    static string asked = "";
    static bool known, refuse;
    static IntPtr setting, table, view;
    static void Check(string name, bool ok) { count++; if (!ok) fail++; Console.WriteLine((ok ? "ok    " : "FAIL  ") + name); }
    static int Bits(float f) { return BitConverter.ToInt32(BitConverter.GetBytes(f), 0); }
    static float Now { get { return BitConverter.ToSingle(BitConverter.GetBytes(Marshal.ReadInt32(setting, 8)), 0); } set { Marshal.WriteInt32(setting, 8, Bits(value)); } }

    sealed class Loaded
    {
        public IntPtr Module; public Scene Draw; public int Entry;
        public void World(bool on) { Marshal.WriteInt32(Module, View.World, on ? 1 : 0); }
        public int Flag { get { return Marshal.ReadInt32(Module, Refused); } }
        public void Reset() { Marshal.WriteInt32(Module, Refused, 0); finds = stores = others = 0; refuse = false; known = true; World(true); }
        public void Frames(int n) { for (int i = 0; i < n; i++) Draw(view); }
        public void Free() { if (!FreeLibrary(Module)) throw new Win32Exception(); }
    }

    static Loaded Load(string file)
    {
        IntPtr m = LoadLibraryExW(file, IntPtr.Zero, 1);
        if (m == IntPtr.Zero) throw new Win32Exception();
        uint before;
        if (!VirtualProtect(m + Imports, (UIntPtr)4, 4, out before)) throw new Win32Exception();
        Marshal.WriteIntPtr(m, Imports, Marshal.GetFunctionPointerForDelegate(section));
        GetRefApi start = (GetRefApi)Marshal.GetDelegateForFunctionPointer(m + 0x13430, typeof(GetRefApi));
        IntPtr api = start(0x3C, table);
        IntPtr draw = Marshal.ReadIntPtr(m, 0x748E94);
        return new Loaded { Module = m, Entry = draw.ToInt32() - m.ToInt32(), Draw = (Scene)Marshal.GetDelegateForFunctionPointer(draw, typeof(Scene)) };
    }

    static readonly Section section = delegate { };
    static readonly Find find = delegate(IntPtr name) { finds++; asked = Marshal.PtrToStringAnsi(name); return known ? setting : IntPtr.Zero; };
    static readonly Store store = delegate(IntPtr to, float value) { stores++; last = value; if (to == setting && !refuse) Now = value; };
    static readonly Other other = delegate { others++; };

    static int Main(string[] a)
    {
        SetErrorMode(0x8007);
        if (IntPtr.Size != 4) { Console.WriteLine("Build with /platform:x86"); return 2; }
        int fov = int.Parse(a[2]);
        table = Marshal.AllocHGlobal(0xB4 * 4); setting = Marshal.AllocHGlobal(0x40); view = Marshal.AllocHGlobal(0x100);
        for (int i = 0; i < 0x40; i++) Marshal.WriteByte(setting, i, 0);
        for (int i = 0; i < 0x100; i++) Marshal.WriteByte(view, i, (byte)i);
        for (int i = 0; i < 0xB4; i++) Marshal.WriteIntPtr(table, i * 4, Marshal.GetFunctionPointerForDelegate(other));
        Marshal.WriteIntPtr(table, 0x101D4A3C - 0x101D49D8, Marshal.GetFunctionPointerForDelegate(find));
        Marshal.WriteIntPtr(table, 0x101D4A84 - 0x101D49D8, Marshal.GetFunctionPointerForDelegate(store));

        Loaded plain = Load(a[0]);
        Check("without a FOV the game gets the original scene function", plain.Entry == 0x25BF0);
        plain.Reset(); Now = 80; plain.Frames(3);
        Check("and nothing is looked up or set", finds == 0 && stores == 0 && others == 0 && Now == 80);
        plain.Free();

        Loaded m = Load(a[1]);
        Check("with FOV " + fov + " the game gets our function, loaded at 0x" + m.Module.ToString("X"), m.Entry == 0x10B600);
        Check("the memory flag starts at 0", m.Flag == 0);
        m.Reset(); m.World(false); Now = 80; m.Frames(3);
        Check("no mission loaded: nothing is looked up", finds == 0 && stores == 0 && Now == 80);
        m.Reset(); known = false; m.Frames(3);
        Check("setting not there yet: nothing is set, no crash", finds == 3 && stores == 0 && Now == 80);
        Check("the name asked for is cg_fov", asked == "cg_fov");
        m.Reset(); Now = 80; m.Frames(100);
        Check("80 becomes " + fov + ", set " + stores + " time(s) in 100 pictures", Now == fov && stores == (fov == 80 ? 0 : 1) && (stores == 0 || last == fov));
        m.Reset(); Now = 55; m.Frames(100);
        Check("a scene that sets 55 keeps it", Now == 55 && stores == 0);
        Now = fov; m.Frames(5);
        Check("and the number it puts back stays", Now == fov && stores == 0);
        m.Reset(); bool good = true;
        for (int old = 65; old <= 105; old++) { Now = old; m.Frames(1); good &= Now == fov; }
        Check("a save made with any number from 65 to 105 gets " + fov, good);
        foreach (float odd in new float[] { 0, 1, 10, 20, 50, 64.99f, 105.01f, 160, -80, float.NaN, float.PositiveInfinity })
        {
            m.Reset(); Now = odd; int was = Bits(Now); m.Frames(2);
            Check("left alone: " + odd.ToString(System.Globalization.CultureInfo.InvariantCulture), Bits(Now) == was && stores == 0);
        }
        m.Reset(); Marshal.WriteInt32(setting, 8, 80); m.Frames(2);
        Check("a whole number setting would be left alone", Marshal.ReadInt32(setting, 8) == 80 && stores == 0);
        if (fov != 80)
        {
            m.Reset(); Now = 80; refuse = true; m.Frames(100);
            Check("if the game refuses, it is tried once and not again", stores == 1 && m.Flag == 1 && Now == 80);
        }
        bool same = true;
        for (int i = 0; i < 0x100; i++) same &= Marshal.ReadByte(view, i) == (byte)i;
        Check("the view handed over is not touched", same);
        Check("no other function of the game is called", others == 0);
        m.Free();

        VirtualAlloc((IntPtr)0x40000000, (UIntPtr)0x10000, 0x2000, 1);
        m = Load(a[1]); m.Reset(); Now = 80; m.Frames(10);
        Check("same at another load address, 0x" + m.Module.ToString("X"), m.Module.ToInt32() != 0x40000000 && m.Entry == 0x10B600 && Now == fov && asked == "cg_fov");
        m.Free();
        GC.KeepAlive(section); GC.KeepAlive(find); GC.KeepAlive(store); GC.KeepAlive(other);
        Console.WriteLine(count + " checks, " + fail + " failed");
        return fail == 0 ? 0 : 1;
    }
}
