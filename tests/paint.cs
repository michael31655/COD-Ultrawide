using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Drawing;
using System.Drawing.Imaging;
using System.Reflection;
using System.Runtime.InteropServices;
using System.Threading;
using System.Windows.Forms;

static class Paint
{
    [DllImport("user32.dll")] static extern bool ShowWindow(IntPtr window, int how);
    [DllImport("user32.dll")] static extern bool PrintWindow(IntPtr window, IntPtr dc, uint how);
    [DllImport("user32.dll")] static extern IntPtr GetDC(IntPtr window);
    [DllImport("user32.dll")] static extern int ReleaseDC(IntPtr window, IntPtr dc);
    [DllImport("user32.dll")] static extern IntPtr SetThreadDpiAwarenessContext(IntPtr context);
    [DllImport("gdi32.dll")] static extern bool BitBlt(IntPtr to, int x, int y, int w, int h, IntPtr from, int fx, int fy, uint how);

    [DllImport("dwmapi.dll")] static extern int DwmSetWindowAttribute(IntPtr window, int name, ref int value, int size);

    static string Keep;

    static bool Painted(Form form, int how)
    {
        Size size = form.ClientSize;
        int left = 0, top = 0;
        if (how != 0) { Point p = form.PointToScreen(Point.Empty); left = p.X - form.Left; top = p.Y - form.Top; }
        using (Bitmap all = new Bitmap(form.Width, form.Height, PixelFormat.Format32bppRgb))
        {
            using (Graphics g = Graphics.FromImage(all))
            {
                IntPtr dc = g.GetHdc();
                if (how == 0) { IntPtr from = GetDC(form.Handle); BitBlt(dc, 0, 0, size.Width, size.Height, from, 0, 0, 0x00CC0020); ReleaseDC(form.Handle, from); }
                else PrintWindow(form.Handle, dc, how == 1 ? 0u : 2u);
                g.ReleaseHdc(dc);
            }
            if (Keep != null) all.Save(Keep + (how == 0 ? "-window.png" : how == 1 ? "-asked.png" : "-composed.png"), ImageFormat.Png);
            BitmapData data = all.LockBits(new Rectangle(0, 0, all.Width, all.Height), ImageLockMode.ReadOnly, PixelFormat.Format32bppRgb);
            int[] pixels = new int[all.Width * all.Height];
            Marshal.Copy(data.Scan0, pixels, 0, pixels.Length);
            all.UnlockBits(data);
            int black = 0, count = 0;
            HashSet<int> colors = new HashSet<int>();
            for (int y = top; y < top + size.Height - 2; y += 2)
                for (int x = left; x < left + size.Width - 2; x += 2) { int c = pixels[y * all.Width + x] & 0xFFFFFF; colors.Add(c); count++; if (c == 0) black++; }
            return black * 50 < count && colors.Count > 60;
        }
    }

    [STAThread]
    static int Main(string[] args)
    {
        SetThreadDpiAwarenessContext(new IntPtr(-4));
        Application.EnableVisualStyles();
        Application.SetCompatibleTextRenderingDefault(false);
        Assembly game = Assembly.LoadFrom(args[0]);
        Form form = (Form)Activator.CreateInstance(game.GetType("MenuWindow", true), true);
        form.ShowInTaskbar = false;
        form.StartPosition = FormStartPosition.Manual;
        Rectangle screen = Screen.PrimaryScreen.WorkingArea;
        form.Location = new Point(screen.Left + (screen.Width - form.Width) / 2, screen.Top + (screen.Height - form.Height) / 2);
        if (args.Length > 1) { IntPtr made = form.Handle; form.GetType().GetMethod("Arrange", BindingFlags.NonPublic | BindingFlags.Instance).Invoke(form, new object[] { float.Parse(args[1]) / 100 }); }
        if (args.Length > 2) Keep = args[2];
        int paints = 0;
        long first = -1;
        Stopwatch watch = new Stopwatch();
        form.Paint += delegate { paints++; if (first < 0) first = watch.ElapsedMilliseconds; };
        watch.Start();
        int cloak = 1;
        if (DwmSetWindowAttribute(form.Handle, 13, ref cloak, 4) != 0) { Console.WriteLine("not cloaked"); return 1; }
        ShowWindow(form.Handle, 8);
        while (paints == 0 && watch.ElapsedMilliseconds < 2000) Application.DoEvents();
        string line = form.ClientSize.Width + " wide, paints " + paints + " first " + first + " ms";
        int[] waits = { 0, 20, 150 };
        foreach (int wait in waits)
        {
            Stopwatch pause = Stopwatch.StartNew();
            while (pause.ElapsedMilliseconds < wait) { Application.DoEvents(); Thread.Sleep(2); }
            line += " paints " + paints + " | " + wait + " own " + (Painted(form, 0) ? 1 : 0) + (wait < 150 ? "" : " asked " + (Painted(form, 1) ? 1 : 0) + " composed " + (Painted(form, 2) ? 1 : 0));
        }
        Console.WriteLine(line + " | paints " + paints);
        form.Dispose();
        return 0;
    }
}
