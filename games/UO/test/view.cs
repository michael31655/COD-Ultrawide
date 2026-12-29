using System; using System.Collections.Generic; using System.Runtime.InteropServices;

static class View
{
    [DllImport("kernel32", SetLastError = true, CharSet = CharSet.Unicode)] static extern IntPtr LoadLibrary(string f);
    [DllImport("kernel32")] static extern IntPtr GetProcAddress(IntPtr m, string n);
    [DllImport("kernel32")] static extern IntPtr VirtualAlloc(IntPtr a, IntPtr s, uint t, uint p);
    [UnmanagedFunctionPointer(CallingConvention.Cdecl)] delegate int Engine(int n, int a, int b, int c, int d, int e, int f, int g, int h, int i);
    [UnmanagedFunctionPointer(CallingConvention.Cdecl)] delegate void Entry(IntPtr engine);
    [UnmanagedFunctionPointer(CallingConvention.Cdecl)] delegate int None();
    [UnmanagedFunctionPointer(CallingConvention.Cdecl)] delegate int One(int a);
    [UnmanagedFunctionPointer(CallingConvention.Cdecl)] delegate void Two(int a, int b);

    static int total, failed;
    static void Check(string name, bool ok, string more = "")
    {
        total++;
        if (!ok) { failed++; Console.WriteLine("FAIL  " + name + "  " + more); }
    }
    static bool Near(double a, double b, double by = 0.003) { return Math.Abs(a - b) <= by; }
    static float Real(int i) { return BitConverter.ToSingle(BitConverter.GetBytes(i), 0); }
    static int Bits(float f) { return BitConverter.ToInt32(BitConverter.GetBytes(f), 0); }
    static double Half(double deg) { return Math.Tan(deg * Math.PI / 360); }
    static double Angle(double half) { return Math.Atan(half) * 360 / Math.PI; }

    sealed class Dll
    {
        readonly int module, width, height, weapon, mounted, project;
        readonly Engine engine;
        public int[] Scene;

        public Dll(string file, int w, int h)
        {
            width = w; height = h; engine = Answer;
            module = (int)LoadLibrary(file);
            if (module == 0) throw new Exception(file + " not loaded, error " + Marshal.GetLastWin32Error());
            Call<Entry>((int)GetProcAddress((IntPtr)module, "dllEntry"))(Marshal.GetFunctionPointerForDelegate(engine));
            Call<Engine>(Get(0x3006E980))(0x50, (int)VirtualAlloc(IntPtr.Zero, (IntPtr)0x8000, 0x3000, 4), 0, 0, 0, 0, 0, 0, 0, 0);
            weapon = (int)VirtualAlloc(IntPtr.Zero, (IntPtr)0x1000, 0x3000, 4);
            int table = (int)VirtualAlloc(IntPtr.Zero, (IntPtr)0x1000, 0x3000, 4);
            mounted = (int)VirtualAlloc(IntPtr.Zero, (IntPtr)0x1000, 0x3000, 4);
            Marshal.WriteInt32((IntPtr)(table + 4), weapon); Marshal.WriteInt32((IntPtr)(table + 8), mounted);
            Set(0x3026DF88, 3); Marshal.WriteByte((IntPtr)At(0x3027B743 + 3 * 0x188), 2);
            Set(0x3013D478, table); Set(0x3026DAAC, 1); Set(0x30275DF0, weapon);
            byte[] code = { 0x56, 0x57, 0x8B, 0x7C, 0x24, 12, 0x8B, 0x74, 0x24, 16, 0xB8, 0, 0, 0, 0, 0xFF, 0xD0, 0x5F, 0x5E, 0xC3 };
            BitConverter.GetBytes(At(0x30010E40)).CopyTo(code, 11);
            project = (int)VirtualAlloc(IntPtr.Zero, (IntPtr)0x1000, 0x3000, 0x40);
            Marshal.Copy(code, 0, (IntPtr)project, code.Length);
        }
        int Answer(int n, int a, int b, int c, int d, int e, int f, int g, int h, int i)
        {
            if (n == 0x50) { Marshal.WriteInt32((IntPtr)(a + 0x84), width); Marshal.WriteInt32((IntPtr)(a + 0x88), height); }
            if (n == 0x47) { Scene = new int[20]; Marshal.Copy((IntPtr)a, Scene, 0, 20); }
            return 0;
        }
        static T Call<T>(int p) { return (T)(object)Marshal.GetDelegateForFunctionPointer((IntPtr)p, typeof(T)); }
        int At(int a) { return a - 0x30000000 + module; }
        int Get(int a) { return Marshal.ReadInt32((IntPtr)At(a)); }
        void Set(int a, int v) { Marshal.WriteInt32((IntPtr)At(a), v); }
        public float Factor { get { return Real(Get(0x30275F38)); } }
        public float Fov(int n) { return Real(Scene[4 + n]); }

        public void Frame(float fov, float aimed, float aimFov, int flags, float gunFov = 55)
        {
            Marshal.WriteInt32((IntPtr)(mounted + 0x274), Bits(gunFov));
            Marshal.WriteInt32((IntPtr)(weapon + 0x328), 1);
            Marshal.WriteInt32((IntPtr)(weapon + 0x274), Bits(aimFov));
            Marshal.WriteInt32((IntPtr)(weapon + 0x278), Bits(1)); Marshal.WriteInt32((IntPtr)(weapon + 0x27C), Bits(1));
            Set(0x303404C8, Bits(fov)); Set(0x3026DAB4, Bits(aimed)); Set(0x3026DA58, flags);
            for (int k = 0; k < 20; k++) Set(0x30275EB0 + 4 * k, 0);
            Set(0x30275EB8, width); Set(0x30275EBC, height);
            Set(0x30275ED4, Bits(1)); Set(0x30275EE4, Bits(1)); Set(0x30275EF4, Bits(1));
            Call<None>(At(0x3002CF50))();
            Call<One>(At(0x3002A710))(At(0x30275EB0));
        }
        public double[] Aim(float up, float side)
        {
            Set(0x30276688, Bits(up)); Set(0x3027668C, Bits(side));
            Call<Two>(project)(weapon + 0x800, weapon + 0x804);
            return new double[] { Real(Marshal.ReadInt32((IntPtr)(weapon + 0x800))), Real(Marshal.ReadInt32((IntPtr)(weapon + 0x804))) };
        }
    }

    static int Main(string[] a)
    {
        bool stock = a[0] == "stock"; int w = int.Parse(a[2]), h = int.Parse(a[3]);
        double wide = Math.Max(1, 3.0 * w / (4.0 * h));
        bool ours = !stock && wide > 1;
        Dll d = new Dll(a[1], w, h);
        var seen = new List<string>();
        for (int fov = 65; fov <= 105; fov++)
        {
            d.Frame(fov, 0, 50, 0);
            double x = ours ? Angle(wide * Half(fov)) : fov, y = ours ? Angle(0.75 * Half(fov)) : Angle(Half(fov) * h / w);
            Check("view " + fov, Near(d.Fov(0), x) && Near(d.Fov(1), y), d.Fov(0) + " " + d.Fov(1) + " wanted " + x + " " + y);
            Check("mouse factor " + fov, Near(d.Factor, 1, 1e-5), d.Factor.ToString());
            foreach (float side in new[] { 0f, 2f, -5f })
            {
                double[] p = d.Aim(side / 2, side);
                double sx = p[0] * w / 640 / (ours ? wide : 1), sy = p[1] * h / 480;
                double rx = -w / 2.0 * Math.Tan(side * Math.PI / 180) / Half(d.Fov(0)), ry = h / 2.0 * Math.Tan(side / 2 * Math.PI / 180) / Math.Cos(side * Math.PI / 180) / Half(d.Fov(1));
                Check("crosshair place " + fov + " " + side, Near(sx, rx, 0.05) && Near(Math.Abs(sy), Math.Abs(ry), 0.05), sx + " " + sy + " wanted " + rx + " " + ry);
            }
            foreach (float zoom in new[] { 16f, 50f, 65f, 80f })
            {
                d.Frame(fov, 1, zoom, 0);
                Check("aimed " + fov + " " + zoom, Near(d.Fov(0), ours ? Angle(wide * Half(zoom)) : zoom) && Near(d.Factor, zoom / fov, 1e-4), d.Fov(0) + " " + d.Factor);
                d.Frame(fov, 0.5f, zoom, 0);
                double mid = (fov + zoom) / 2;
                Check("half aimed " + fov + " " + zoom, Near(d.Fov(0), ours ? Angle(wide * Half(mid)) : mid) && Near(d.Factor, mid / fov, 1e-4), d.Fov(0) + " " + d.Factor);
            }
            foreach (int flag in new[] { 0x2000, 0x4000, 0x6000 })
                foreach (float[] gun in new[] { new[] { 55f, 55f }, new[] { 30f, 30f }, new[] { 99f, 99f }, new[] { 0f, 55f }, new[] { 29f, 55f }, new[] { 120f, 55f } })
                {
                    d.Frame(fov, 0, 50, flag, gun[0]);
                    Check("mounted " + fov + " " + gun[0], Near(d.Fov(0), ours ? Angle(wide * Half(gun[1])) : gun[1]) && Near(d.Factor, gun[1] / fov, 1e-4), d.Fov(0) + " " + d.Factor);
                }
            foreach (float aimed in new[] { 0f, 1f })
            {
                d.Frame(fov, aimed, 50, 0x100000);
                Check("tank keeps the setting " + fov, Near(d.Fov(0), x) && Near(d.Factor, 1, 1e-5), d.Fov(0).ToString());
            }
            if (fov == 65 || fov == 80 || fov == 95 || fov == 105) { d.Frame(fov, 0, 50, 0); seen.Add(fov + " = " + d.Fov(0).ToString("0.0") + " x " + d.Fov(1).ToString("0.0")); }
        }
        foreach (float[] v in new[] { new[] { 0f, 1f }, new[] { -5f, 1f }, new[] { 200f, 160f }, new[] { 160f, 160f } })
        {
            d.Frame(v[0], 0, 50, 0);
            double x = ours ? Angle(wide * Half(v[1])) : v[1];
            Check("limit " + v[0], Near(d.Fov(0), x), d.Fov(0) + " wanted " + x);
        }
        Console.WriteLine(a[0] + " " + w + "x" + h + ": " + total + " checks, " + failed + " failed   [" + string.Join("; ", seen.ToArray()) + "]");
        return failed > 0 ? 1 : 0;
    }
}
