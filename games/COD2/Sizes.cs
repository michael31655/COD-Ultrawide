// The sizes in the installer's list. The usual ones are in the shared menu. A screen with another wide size gets
// its own line, and so does an installed size that is not in the list. Same file in games/COD1, games/UO and games/COD2.
using System;
using System.Runtime.InteropServices;

internal static partial class Game
{
    [DllImport("user32", EntryPoint = "GetDC")] static extern IntPtr ScreenDC(IntPtr window);
    [DllImport("user32", EntryPoint = "ReleaseDC")] static extern int FreeDC(IntPtr window, IntPtr dc);
    [DllImport("gdi32", EntryPoint = "GetDeviceCaps")] static extern int DeviceCaps(IntPtr dc, int index);

    // Width and height of the main screen in real pixels, whatever the display scaling is. Tests replace this.
    internal static Func<int[]> Screen = delegate
    {
        IntPtr dc = ScreenDC(IntPtr.Zero);
        int[] size = { DeviceCaps(dc, 118), DeviceCaps(dc, 117) };
        FreeDC(IntPtr.Zero, dc);
        return size;
    };

    // Wider than 16:9 and up to 32:9, which is what the mod was made and tested for.
    static bool Supported(int width, int height)
    {
        return height >= 600 && width <= 16384 && width * 9L > height * 16L && width * 9L <= height * 32L;
    }

    static int IndexOf(int width, int height)
    {
        return Array.FindIndex(Choices, delegate(Preset p) { return p.Width == width && p.Height == height; });
    }

    // The place of this size in the list. Adds it if needed. -1: a shape the mod does not support.
    static int AddSize(int width, int height, string note)
    {
        int i = IndexOf(width, height);
        if (i >= 0 || !Supported(width, height)) return i;
        double tenths = Math.Round(90.0 * width / height) / 10; // 32:9 is 32, 16:9 is 16
        string shape = tenths == 32 ? "32:9" : Math.Abs(tenths - 21.4) < .45 ? "21:9" : tenths == 21.6 ? "24:10" : tenths == 28.8 ? "32:10"
            : ((double)width / height).ToString("0.00", System.Globalization.CultureInfo.InvariantCulture) + ":1";
        Preset[] all = Choices;
        Array.Resize(ref all, all.Length + 1); // at the end, so the places of the others stay the same
        all[all.Length - 1] = new Preset(shape, width, height, note);
        Choices = all;
        return all.Length - 1;
    }

    // The size of the main screen, otherwise 5120 x 1440.
    static int ScreenChoice()
    {
        int[] s = Screen();
        int i = AddSize(s[0], s[1], "    (this screen)");
        return i < 0 ? IndexOf(5120, 1440) : i;
    }
}
