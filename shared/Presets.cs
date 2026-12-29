using System.Windows.Forms;

internal sealed class Preset
{
    public readonly string Family, Modes;
    public readonly float Ratio;
    public readonly int Width, Height;

    public Preset(string family, int width, int height, string extra = "")
    {
        Family = family;
        Width = width;
        Height = height;
        Modes = width + " x " + height + extra;
        Ratio = (float)width / height;
    }

    public Preset(int width, int height)
    {
        Family = "";
        Width = width;
        Height = height;
        Modes = "Automatic, follows the resolution set in the game";
        Ratio = (float)width / height;
    }

    public string Shape { get { return Family == "" ? Width + " x " + Height : Family; } }
    public override string ToString() { return Family == "" ? Modes : Family + "     |     " + Modes; }
}

internal static partial class Game
{
#if SIZES
    internal static Preset[] Choices = {
        new Preset("21:9", 2560, 1080), new Preset("21:9", 5120, 2160),
        new Preset("21:9", 3440, 1440),
        new Preset("24:10", 3840, 1600),
        new Preset("32:10", 3840, 1200), new Preset("32:10", 5120, 1600),
        new Preset("32:9", 3840, 1080), new Preset("32:9", 7680, 2160), new Preset("32:9", 5120, 1440)
    };
#elif AUTO
    internal static readonly Preset[] Choices = {
        new Preset(Screen.PrimaryScreen.Bounds.Width, Screen.PrimaryScreen.Bounds.Height)
    };
#else
    internal static readonly Preset[] Choices = {
        new Preset("21:9", 2560, 1080, "    /    5120 x 2160"),
        new Preset("21:9", 3440, 1440),
        new Preset("24:10", 3840, 1600),
        new Preset("32:10", 3840, 1200, "    /    5120 x 1600"),
        new Preset("32:9", 3840, 1080, "    /    5120 x 1440    /    7680 x 2160")
    };
#endif
}
