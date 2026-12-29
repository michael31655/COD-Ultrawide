// Lets Windows load the changed DLLs into this small test program and talks to them in place of the engine.
// Starts no game program and shows no window. Built and run by load.ps1 (32-bit, like the game).
using System; using System.Collections.Generic; using System.IO; using System.Runtime.InteropServices; using System.Text; using System.Text.RegularExpressions;

static class Host
{
    [DllImport("kernel32", SetLastError = true, CharSet = CharSet.Unicode)] static extern IntPtr LoadLibrary(string f);
    [DllImport("kernel32")] static extern IntPtr GetProcAddress(IntPtr m, string n);
    [DllImport("kernel32")] static extern IntPtr VirtualAlloc(IntPtr a, IntPtr s, uint t, uint p);
    [DllImport("kernel32")] static extern bool FreeLibrary(IntPtr m);
    [DllImport("kernel32")] static extern uint SetErrorMode(uint m);
    [DllImport("kernel32")] static extern bool SetEnvironmentVariable(string n, string v);
    [DllImport("user32")] static extern int GetSystemMetrics(int i);
    [DllImport("gdi32")] static extern int GetDeviceCaps(IntPtr dc, int i);
    [DllImport("user32")] static extern IntPtr GetDC(IntPtr w);
    [UnmanagedFunctionPointer(CallingConvention.Cdecl)] delegate int Engine(int n, int a, int b, int c, int d, int e, int f, int g, int h, int i);
    [UnmanagedFunctionPointer(CallingConvention.Cdecl)] delegate void Entry(IntPtr engine);
    [UnmanagedFunctionPointer(CallingConvention.Cdecl)] delegate int Two(int a, int b);
    [UnmanagedFunctionPointer(CallingConvention.Cdecl)] delegate int One(int a);

    static int total, failed;
    static void Check(string name, bool ok, string more = "")
    {
        total++;
        if (!ok) { failed++; Console.WriteLine("FAIL  " + name + "  " + more); }
    }
    static int Bits(float f) { return BitConverter.ToInt32(BitConverter.GetBytes(f), 0); }
    static float Real(int i) { return BitConverter.ToSingle(BitConverter.GetBytes(i), 0); }
    static string Text(int p) { return Marshal.PtrToStringAnsi((IntPtr)p); }
    static int Zero(int bytes) { IntPtr p = Marshal.AllocHGlobal(bytes); Marshal.Copy(new byte[bytes], 0, p, bytes); return (int)p; }

    // A loaded game DLL and its stand-in engine.
    sealed class Dll
    {
        public readonly int Module, Usual;
        public readonly Dictionary<string, string> Cvars = new Dictionary<string, string>();
        public readonly List<string> Commands = new List<string>();
        public Queue<string> Tokens = new Queue<string>();
        public float[] Drawn = new float[4];
        public int Width = 5120, Height = 1440, Config, Picture;
        readonly Engine engine; readonly int click;

        public Dll(string file, int usual, int config, int picture)
        {
            Usual = usual; Config = config; Picture = picture;
            Module = (int)LoadLibrary(file);
            if (Module == 0) throw new Exception(file + " not loaded, error " + Marshal.GetLastWin32Error());
            engine = Answer;
            ((Entry)Marshal.GetDelegateForFunctionPointer(GetProcAddress((IntPtr)Module, "dllEntry"), typeof(Entry)))(Marshal.GetFunctionPointerForDelegate(engine));
            // click(item, key): the game passes them in ESI and ECX
            byte[] code = { 0x56, 0x8B, 0x74, 0x24, 8, 0x8B, 0x4C, 0x24, 12, 0xB8, 0, 0, 0, 0, 0xFF, 0xD0, 0x5E, 0xC3 };
            BitConverter.GetBytes(At(0x400111C0)).CopyTo(code, 10);
            click = (int)VirtualAlloc(IntPtr.Zero, (IntPtr)4096, 0x3000, 0x40);
            Marshal.Copy(code, 0, (IntPtr)click, code.Length);
        }
        public int At(int address) { return address - Usual + Module; }
        public int Read(int p) { return Marshal.ReadInt32((IntPtr)p); }
        public void Write(int p, int v) { Marshal.WriteInt32((IntPtr)p, v); }
        T Function<T>(int p) { return (T)(object)Marshal.GetDelegateForFunctionPointer((IntPtr)p, typeof(T)); }
        public int Sys(int pointer, int n, params int[] a)
        {
            int[] v = new int[9]; a.CopyTo(v, 0);
            return Function<Engine>(Read(At(pointer)))(n, v[0], v[1], v[2], v[3], v[4], v[5], v[6], v[7], v[8]);
        }
        public void Free() { FreeLibrary((IntPtr)Module); }

        int Answer(int n, int a, int b, int c, int d, int e, int f, int g, int h, int i)
        {
            if (n == Config) { Write(a + 0x84, Width); Write(a + 0x88, Height); return 77; }
            if (n == Picture) { Drawn = new[] { Real(a), Real(b), Real(c), Real(d) }; return 99; }
            string v;
            switch (n)
            {
                case 7: Cvars[Text(a)] = Text(b); return 0;
                case 8: Cvars.TryGetValue(Text(a), out v); float x; float.TryParse(v, System.Globalization.NumberStyles.Float, System.Globalization.CultureInfo.InvariantCulture, out x); return Bits(x);
                case 9: Cvars.TryGetValue(Text(a), out v); byte[] s = Encoding.ASCII.GetBytes((v ?? "") + "\0"); Marshal.Copy(s, 0, (IntPtr)b, Math.Min(s.Length, c)); return 0;
                case 0x10: Commands.Add(Text(b)); return 0;
                case 0x49:
                    if (Tokens.Count == 0) return 0;
                    string t = Tokens.Dequeue(); byte[] z = Encoding.ASCII.GetBytes(t.Trim('"') + "\0");
                    Marshal.Copy(new byte[16], 0, (IntPtr)b, 16);
                    if (Regex.IsMatch(t, @"^-?\d+$")) { Write(b, 3); Write(b + 8, int.Parse(t)); Write(b + 12, Bits(int.Parse(t))); }
                    Marshal.Copy(z, 0, (IntPtr)(b + 16), z.Length);
                    return 1;
            }
            return 0;
        }

        // ---- The menu DLL's list items ----
        public int Item(string cvar, IEnumerable<string> tokens, out int result)
        {
            if (Read(At(0x401BE428)) == 0)
            {
                int dc = Zero(0x200);
                Write(dc + 0x60, At(0x40018640)); Write(dc + 0x64, At(0x40018620)); Write(dc + 0x68, At(0x40018600));
                Write(At(0x401BE428), dc);
            }
            int item = Zero(0x400);
            Write(item + 8, Bits(100)); Write(item + 12, Bits(100)); Write(item + 0x4C, 2); Write(item + 0xCC, 12);
            Write(item + 0x11C, (int)Marshal.StringToHGlobalAnsi(cvar));
            Tokens = new Queue<string>(tokens);
            result = Function<Two>(Read(At(0x4003A828)))(item, 1);
            return item;
        }
        public string Entries(int item)
        {
            int data = Read(item + 0x258); string s = "";
            for (int k = 0; k < Read(data + 0x180); k++) s += Text(Read(data + 4 * k)) + "=" + Real(Read(data + 0x100 + 4 * k)) + ";";
            return s;
        }
        public string Shown(int item) { return Text(Function<One>(At(0x400110C0))(item)); }
        public int Click(int item) { return Function<Two>(click)(item, 0xC8); }
    }

    static void Loads(string folder)
    {
        foreach (bool ui in new[] { false, true })
            foreach (bool take in new[] { false, true })
            {
                int usual = ui ? 0x40000000 : 0x30000000, pointer = ui ? 0x4003AA58 : 0x3006E980;
                if (take) VirtualAlloc((IntPtr)usual, (IntPtr)65536, 0x2000, 1);
                Dll d = new Dll(folder + (ui ? "\\uo_uix86.dll" : "\\uo_cgamex86.dll"), usual, ui ? 0x33 : 0x50, ui ? 0x23 : 0x4B);
                int r1 = d.Sys(pointer, d.Config, Zero(0x4000)), r2 = d.Sys(pointer, d.Picture, Bits(2400), Bits(975), Bits(320), Bits(120), 0, 0, Bits(1), Bits(1), 7);
                Check("load", r1 == 77 && r2 == 99 && string.Join(",", d.Drawn) == "2500,975,120,120" && (d.Module != usual) == take, d.Module.ToString("X8") + " " + string.Join(",", d.Drawn));
                d.Free();
            }
    }

    static void Menu(string stock, string patched, string menu)
    {
        string text = Regex.Replace(File.ReadAllText(menu, Encoding.GetEncoding(28591)), @"//[^\n]*|/\*.*?\*/", "", RegexOptions.Singleline);
        var lists = new Dictionary<string, List<string>>();
        foreach (Match m in Regex.Matches(text, @"cvar\s+""(\w+)""\s+cvarFloatList\s*(\{[^}]*\})"))
        {
            lists[m.Groups[1].Value] = new List<string>();
            foreach (Match t in Regex.Matches(m.Groups[2].Value, @"""[^""]*""|[^\s""]+")) lists[m.Groups[1].Value].Add(t.Value);
        }
        if (!lists.ContainsKey("ui_r_mode")) throw new Exception("No Video Mode list in " + menu);
        int ra, rb;
        foreach (string size in new[] { "5120 1440", "3440 1440", "2560 1080", "7680 2160" })
        {
            Dll a = new Dll(stock + "\\uo_uix86.dll", 0x40000000, 0x33, 0x23), b = new Dll(patched + "\\uo_uix86.dll", 0x40000000, 0x33, 0x23);
            string label = size.Replace(' ', '*');
            foreach (Dll d in new[] { a, b }) { d.Cvars["r_customwidth"] = size.Split(' ')[0]; d.Cvars["r_customheight"] = size.Split(' ')[1]; d.Cvars["ui_r_mode"] = "-1"; }
            foreach (var l in lists)
            {
                int x = a.Item(l.Key, l.Value, out ra), y = b.Item(l.Key, l.Value, out rb);
                Check(l.Key, ra == 1 && rb == 1 && a.Entries(x).Length > 0 && b.Entries(y) == a.Entries(x) + (l.Key == "ui_r_mode" ? label + "=-1;" : ""), b.Entries(y));
                if (l.Key != "ui_r_mode") continue;
                Check("stock shows nothing for -1", a.Shown(x) == "", a.Shown(x));
                Check("own size shown", b.Shown(y) == label, b.Shown(y));
                string want = Regex.Replace(a.Entries(x), "[^;]*=", "") + "-1;", got = "";
                for (int k = want.Split(';').Length - 1; k > 0; k--) { Check("click taken", b.Click(y) == 1); got += b.Cvars["ui_r_mode"] + ";"; }
                Check("click order", got == want, got);
            }
            a.Free(); b.Free();
        }
        string many = "{"; for (int k = 0; k < 31; k++) many += " \"m\" " + k;
        foreach (string[] c in new[] { new[] { "no custom size", "", "", "{ \"a\" 3 }", "" }, new[] { "silly size", "50", "1000000", "{ \"a\" 3 }", "" },
            // the engine gives a minus sign as a word of its own
            new[] { "already there", "5120", "1440", "{ \"a\" 3 \"b\" - 1 }", "" }, new[] { "31 entries", "5120", "1440", many + " }", "5120*1440=-1;" },
            new[] { "32 entries", "5120", "1440", many + " \"n\" 77 }", "" }, new[] { "damaged list", "5120", "1440", "{ \"a\" 3", "" } })
        {
            Dll a = new Dll(stock + "\\uo_uix86.dll", 0x40000000, 0x33, 0x23), b = new Dll(patched + "\\uo_uix86.dll", 0x40000000, 0x33, 0x23);
            foreach (Dll d in new[] { a, b }) { d.Cvars["r_customwidth"] = c[1]; d.Cvars["r_customheight"] = c[2]; }
            int x = a.Item("ui_r_mode", c[3].Split(' '), out ra), y = b.Item("ui_r_mode", c[3].Split(' '), out rb);
            Check(c[0], ra == rb && b.Entries(y) == a.Entries(x) + c[4], ra + " " + rb + " " + b.Entries(y));
            a.Free(); b.Free();
        }
    }

    // The log is written beside the running program, which is this one.
    static void Log(string folder)
    {
        string log = Path.Combine(AppDomain.CurrentDomain.BaseDirectory, "COD-Ultrawide-UO.log");
        Action<int, int> start = delegate(int w, int h) {
            Dll d = new Dll(folder + "\\uo_uix86.dll", 0x40000000, 0x33, 0x23) { Width = w, Height = h };
            d.Sys(0x4003AA58, 0x33, Zero(0x4000)); d.Free(); };
        Func<string, int> count = delegate(string s) { return Regex.Matches(File.ReadAllText(log), s).Count; };
        SetEnvironmentVariable("COD-Ultrawide-UO.log", null);
        File.WriteAllText(log, "left over from an older game start");
        start(5120, 1440);
        Check("new log", count("left over") == 0 && count(@"Game started \d{4}-\d\d-\d\d \d\d:\d\d:\d\d\r\n") == 1 && count("Video restarted") == 0, File.ReadAllText(log));
        Check("size logged", count("5120") > 0 && count("1440") > 0, File.ReadAllText(log));
        start(1280, 1024);
        Check("restart appends", count("Game started") == 1 && count(@"Video restarted \d{4}-") == 1 && count("1280") > 0 && count("5120") > 0, File.ReadAllText(log));
        SetEnvironmentVariable("COD-Ultrawide-UO.log", null);
        using (File.Open(log, FileMode.Open, FileAccess.Read, FileShare.None)) start(5120, 1440);
        Check("locked log does no harm", count("Video restarted") == 1);
        File.SetAttributes(log, FileAttributes.ReadOnly);
        SetEnvironmentVariable("COD-Ultrawide-UO.log", null);
        start(5120, 1440);
        File.SetAttributes(log, FileAttributes.Normal);
        Check("read-only log does no harm", count("Video restarted") == 1);
        SetEnvironmentVariable("COD-Ultrawide-UO.log", null);
        start(5120, 1440);
        Console.WriteLine(File.ReadAllText(log));
    }

    // What the menu DLL does when the game starts, with the size filled in as the installer does it.
    static void Start(string folder)
    {
        string file = Path.Combine(AppDomain.CurrentDomain.BaseDirectory, "stamped.dll");
        byte[] bytes = File.ReadAllBytes(folder + "\\uo_uix86.dll");
        int spot = Encoding.GetEncoding(28591).GetString(bytes).IndexOf("COD-ULTRAWIDE-S\0") + 16;
        BitConverter.GetBytes(5120).CopyTo(bytes, spot); BitConverter.GetBytes(1440).CopyTo(bytes, spot + 4);
        File.WriteAllBytes(file, bytes);
        foreach (string[] c in new[] {
            // This program starts unaware of display scaling, like the game without the Windows setting. The first
            // start must notice that if scaling is in use, and only then.
            new[] { "display scaling", "-1", "5120", "1440", "0", GetDeviceCaps(GetDC(IntPtr.Zero), 118) != GetSystemMetrics(0) ? "vid_restart" : "" },
            // name, r_mode, width, height, tried, video restart expected
            new[] { "settings in place", "-1", "5120", "1440", "0", "" }, new[] { "player picked a mode", "8", "5120", "1440", "0", "" },
            new[] { "settings missing", "3", "1600", "1024", "0", "vid_restart" }, new[] { "settings missing, already tried", "3", "1600", "1024", "1", "" } })
        {
            Dll d = new Dll(file, 0x40000000, 0x33, 0x23);
            d.Cvars["r_mode"] = c[1]; d.Cvars["r_customwidth"] = c[2]; d.Cvars["r_customheight"] = c[3]; d.Cvars["uw_tried"] = c[4]; d.Cvars["r_fullscreen"] = "1"; d.Cvars["r_ignorehwgamma"] = "0";
            d.Sys(0x4003AA58, 0x33, Zero(0x4000));
            string run = string.Join("|", d.Commands).TrimEnd(';', '\n', ' ');
            Check(c[0], run == c[5], run);
            bool set = c[5] != "" && c[1] != "-1";
            Check(c[0] + ", settings", d.Cvars["r_mode"] == (set ? "-1" : c[1]) && d.Cvars["r_customwidth"] == (set ? "5120" : c[2]) && d.Cvars["r_customheight"] == (set ? "1440" : c[3]) && d.Cvars["r_fullscreen"] == "1", d.Cvars["r_mode"]);
            d.Free();
        }
    }

    static int Main(string[] a)
    {
        SetErrorMode(0x8007);
        if (a[0] == "load") Loads(a[1]);
        if (a[0] == "menu") Menu(a[2], a[1], a[3]);
        if (a[0] == "log") Log(a[1]);
        if (a[0] == "start") Start(a[1]);
        Console.WriteLine(a[0] + ": " + total + " checks, " + failed + " failed");
        return failed;
    }
}
