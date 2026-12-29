using System;
using System.IO;
using System.Runtime.InteropServices;
using System.Text;
using System.Text.RegularExpressions;

internal static partial class Game
{
    static readonly string[,] VramFixes = {
        { "r_videoMemoryScale", "0" }, { "in_mouse", "2" },
        { "sm_cacheSunShadow", "Disabled" }, { "sm_cacheSpotShadows", "Disabled" }
    };
    static readonly Encoding ConfigText = Encoding.GetEncoding(28591);
    static string ConfigPath { get { return Path.Combine(Folder, "players2", "config.cfg"); } }
    static string ConfigBackup { get { return ConfigPath + ".before-high-vram.bak"; } }

    static Match FindSetting(string text, string name)
    {
        return Regex.Match(text, "^(seta " + Regex.Escape(name) + " \")([^\"\r\n]*)\"", RegexOptions.Multiline);
    }

    static string SetSetting(string text, string name, string value)
    {
        Match m = FindSetting(text, name);
        if (m.Success) return text.Substring(0, m.Groups[2].Index) + value + text.Substring(m.Groups[2].Index + m.Groups[2].Length);
        string line = text.Contains("\r\n") ? "\r\n" : "\n";
        return text + (text.Length == 0 || text.EndsWith("\n") ? "" : line) + "seta " + name + " \"" + value + "\"" + line;
    }

    internal static bool VramApplied
    {
        get
        {
            try
            {
                if (!File.Exists(ConfigPath)) return false;
                string text = File.ReadAllText(ConfigPath, ConfigText);
                for (int i = 0; i < VramFixes.GetLength(0); i++)
                    if (FindSetting(text, VramFixes[i, 0]).Groups[2].Value != VramFixes[i, 1]) return false;
                return true;
            }
            catch (IOException) { return false; }
            catch (UnauthorizedAccessException) { return false; }
        }
    }
    internal static bool VramCanUndo { get { return File.Exists(ConfigBackup); } }

    internal static void ChangeVram(bool apply)
    {
        if (Running.Named("s1_sp64_ship") || Running.Named("s1_mp64_ship"))
            throw new IOException("Close Advanced Warfare before making changes.");
        if (!File.Exists(ConfigPath))
            throw new IOException("There is no settings file yet. Start the campaign once, close it, then try again.");
        if (((File.GetAttributes(ConfigPath) | File.GetAttributes(Path.GetDirectoryName(ConfigPath))) & FileAttributes.ReparsePoint) != 0)
            throw new IOException("The settings file is a link. No changes made.");
        string text = File.ReadAllText(ConfigPath, ConfigText), saved = null;
        if (apply) { if (!File.Exists(ConfigBackup)) File.Copy(ConfigPath, ConfigBackup); }
        else saved = File.ReadAllText(ConfigBackup, ConfigText);
        for (int i = 0; i < VramFixes.GetLength(0); i++)
        {
            string value = VramFixes[i, 1];
            if (!apply)
            {
                Match old = FindSetting(saved, VramFixes[i, 0]);
                if (!old.Success) continue;
                value = old.Groups[2].Value;
            }
            text = SetSetting(text, VramFixes[i, 0], value);
        }
        WriteConfig(text);
        if (!apply) File.Delete(ConfigBackup);
    }

    static void WriteConfig(string text)
    {
        string temp = ConfigPath + "." + Guid.NewGuid().ToString("N") + ".tmp";
        try
        {
            File.WriteAllText(temp, text, ConfigText);
            File.Replace(temp, ConfigPath, null);
        }
        finally { if (File.Exists(temp)) File.Delete(temp); }
        if (File.ReadAllText(ConfigPath, ConfigText) != text) throw new IOException("The settings file did not verify.");
    }

    [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Unicode)]
    struct ScreenMode
    {
        [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 32)] public string Name;
        public ushort Version, Driver, Size, Extra;
        public int Fields, X, Y, Orientation, FixedOutput;
        public short Color, Duplex, YResolution, TTOption, Collate;
        [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 32)] public string Form;
        public ushort LogPixels;
        public int Bits, Width, Height, Flags, Frequency, A, B, C, D, E, F, G, H;
    }
    [DllImport("user32.dll", CharSet = CharSet.Unicode)]
    static extern bool EnumDisplaySettingsW(string device, int mode, ref ScreenMode found);

    internal static string FitFullscreen()
    {
        try
        {
            ScreenMode screen = new ScreenMode();
            screen.Size = (ushort)Marshal.SizeOf(typeof(ScreenMode));
            if (!File.Exists(ConfigPath) || !EnumDisplaySettingsW(null, -1, ref screen) || screen.Width < 640 || screen.Height < 480) return null;
            if (((File.GetAttributes(ConfigPath) | File.GetAttributes(Path.GetDirectoryName(ConfigPath))) & FileAttributes.ReparsePoint) != 0) return null;
            string text = File.ReadAllText(ConfigPath, ConfigText);
            Match saved = Regex.Match(FindSetting(text, "r_mode").Groups[2].Value, "^([0-9]{3,5})x([0-9]{3,5})$");
            if (!saved.Success) return null;
            double now = double.Parse(saved.Groups[1].Value) / double.Parse(saved.Groups[2].Value), want = (double)screen.Width / screen.Height;
            if (Math.Abs(now - want) < 0.02) return null;
            string size = screen.Width + "x" + screen.Height;
            WriteConfig(SetSetting(text, "r_mode", size));
            return size;
        }
        catch (IOException) { return null; }
        catch (UnauthorizedAccessException) { return null; }
    }
}
