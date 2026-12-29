// The campaign's display settings in main\players\<profile>\config.cfg. Only the lines below are changed.
// The former values go to COD-Ultrawide-COD2.txt beside the game, so undo can put back those lines alone and
// keep everything the player or the game changed since. config_mp.cfg, used by multiplayer, is never opened.
using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Runtime.InteropServices;
using System.Text;
using System.Text.RegularExpressions;

internal static partial class Game
{
    static readonly Encoding Bytes = Encoding.GetEncoding(28591); // every byte survives
    static string Players { get { return Path.Combine(Folder, "main", "players"); } }
    static string RecordPath { get { return Path.Combine(Folder, "COD-Ultrawide-COD2.txt"); } }
    const string RecordTitle = "COD Ultrawide, Call of Duty 2: former settings. Needed by Restore original.";

    sealed class Mode { public int Width, Height, Rate; }
    // For the message in the window.
    internal static string Report = "";
    // Tests replace these two: width, height, rate per mode, and for the desktop.
    static int[][] testModes = null; static int[] testDesktop = null;

    [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Unicode)]
    struct DevMode
    {
        [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 32)] public string Device;
        public ushort SpecVersion, DriverVersion, StructSize, DriverExtra; public uint Fields;
        public int X, Y; public uint Orientation, FixedOutput;
        public short Color, Duplex, YResolution, TTOption, Collate;
        [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 32)] public string Form;
        public ushort LogPixels; public uint BitsPerPel, Width, Height, Flags, Frequency;
        public uint A, B, C, D, E, F, G, H;
    }
    [DllImport("user32.dll", CharSet = CharSet.Unicode)]
    static extern bool EnumDisplaySettingsW(string device, int mode, ref DevMode result);

    // The modes in Windows' order without repeats, which is what Direct3D 9 gives the game. It keeps 256.
    static List<Mode> Modes()
    {
        List<Mode> modes = new List<Mode>();
        Action<int, int, int> add = delegate(int w, int h, int r)
        {
            if (!modes.Any(m => m.Width == w && m.Height == h && m.Rate == r))
                modes.Add(new Mode { Width = w, Height = h, Rate = r });
        };
        if (testModes != null) foreach (int[] m in testModes) add(m[0], m[1], m[2]);
        else
        {
            DevMode d = new DevMode(); d.StructSize = (ushort)Marshal.SizeOf(typeof(DevMode));
            for (int i = 0; EnumDisplaySettingsW(null, i, ref d); i++)
                if (d.BitsPerPel == 32) add((int)d.Width, (int)d.Height, (int)d.Frequency);
        }
        return modes.Take(256).ToList();
    }

    static int[] Desktop() // real pixels, whatever the display scaling is
    {
        if (testDesktop != null) return testDesktop;
        DevMode d = new DevMode(); d.StructSize = (ushort)Marshal.SizeOf(typeof(DevMode));
        return EnumDisplaySettingsW(null, -1, ref d) ? new[] { (int)d.Width, (int)d.Height, (int)d.Frequency } : new[] { 0, 0, 0 };
    }

    // The chosen size at its highest rate. Null if Windows does not list it for this display.
    static Mode Pick(int preset)
    {
        int[] desk = Desktop();
        List<Mode> modes = Modes();
        // With the monitor asleep or switched off, Windows lists only common sizes. The desktop's own mode is still valid.
        if (!modes.Any(m => m.Width == desk[0] && m.Height == desk[1]))
            modes.Add(new Mode { Width = desk[0], Height = desk[1], Rate = desk[2] });
        return modes.Where(m => m.Width == Choices[preset].Width && m.Height == Choices[preset].Height)
            .OrderByDescending(m => m.Rate).FirstOrDefault();
    }

    internal static int Preferred() { return ScreenChoice(); }

    // The file holds only the ratio. The size comes from the config, else from the screen, else the usual size.
    static int SizeFor(float ratio)
    {
        foreach (string config in Configs())
        {
            string[] p = (Value(Bytes.GetString(File.ReadAllBytes(config)), "r_mode") ?? "").Split('x');
            int w, h;
            if (p.Length != 2 || !int.TryParse(p[0], out w) || !int.TryParse(p[1], out h) || h <= 0 || (float)w / h != ratio) continue;
            int i = AddSize(w, h, "");
            if (i >= 0) return i;
        }
        int screen = ScreenChoice(); // 5120 x 1440 if the screen has no wide size
        return Choices[screen].Ratio == ratio ? screen : Array.FindIndex(Choices, c => c.Ratio == ratio);
    }

    // The game starts every subtitle line 120 units from the left edge of the screen, at any screen shape. A unit is
    // 1/480 of the screen height, so a 4:3 screen is 640 wide and the text sits near its middle. This is the same
    // place on a wider screen: 120 units into a 4:3 area in the middle. The game accepts 640 at most and changes a
    // larger number to that, which at 32:9 is 13 units from the ideal place. Test build 3 wrote 653 there.
    const string Subtitles = "cg_subtitlePosX";
    const int SubtitleLimit = 640;
    static string SubtitleX(double ratio) { return Math.Min(SubtitleLimit, (int)Math.Round(120 + (480 * ratio - 640) / 2)).ToString(); }

    // Is this the value we set? For the subtitles also after the game has cut it to its limit.
    static bool Same(string name, string value, string ours)
    {
        int a, b;
        return value == ours || (name == Subtitles && int.TryParse(value, out a) && int.TryParse(ours, out b) &&
            Math.Min(a, SubtitleLimit) == Math.Min(b, SubtitleLimit));
    }

    static Dictionary<string, string> Wanted(Mode mode, int preset)
    {
        Dictionary<string, string> want = new Dictionary<string, string>();
        if (mode != null)
        {
            want["r_mode"] = mode.Width + "x" + mode.Height;
            want["r_displayRefresh"] = mode.Rate + " Hz";
            want["r_fullscreen"] = "1";
        }
        want["r_aspectRatio"] = "auto";
        want[Subtitles] = SubtitleX(mode != null ? (double)mode.Width / mode.Height : Choices[preset].Ratio);
        want["logfile"] = "2"; // the game then writes its own start-up messages to main\console.log
        return want;
    }

    static List<string> Configs()
    {
        List<string> files = new List<string>();
        if (Directory.Exists(Players))
            foreach (string folder in Directory.GetDirectories(Players))
                if (File.Exists(Path.Combine(folder, "config.cfg"))) files.Add(Path.Combine(folder, "config.cfg"));
        return files;
    }
    static string Profile(string config) { return Path.GetFileName(Path.GetDirectoryName(config)); }

    static Regex Line(string name)
    {
        return new Regex("^([ \\t]*seta?[ \\t]+" + Regex.Escape(name) + "[ \\t]+)(\"[^\"\\r\\n]*\"|[^\\s\"]+)([ \\t]*)(\\r?\\n|\\r?$)",
            RegexOptions.IgnoreCase | RegexOptions.Multiline | RegexOptions.CultureInvariant);
    }
    // The game uses the last line for a setting. Null means it has none.
    static string Value(string text, string name)
    {
        MatchCollection found = Line(name).Matches(text);
        return found.Count == 0 ? null : found[found.Count - 1].Groups[2].Value.Trim('"');
    }
    static string SetValue(string text, string name, string value)
    {
        MatchCollection found = Line(name).Matches(text);
        if (found.Count == 0)
        {
            string end = text.Contains("\r\n") ? "\r\n" : "\n";
            return text + (text.Length == 0 || text.EndsWith("\n") ? "" : end) + "seta " + name + " \"" + value + "\"" + end;
        }
        Group last = found[found.Count - 1].Groups[2];
        return text.Substring(0, last.Index) + "\"" + value + "\"" + text.Substring(last.Index + last.Length);
    }
    static string RemoveLine(string text, string name)
    {
        MatchCollection found = Line(name).Matches(text);
        Match last = found[found.Count - 1];
        return text.Remove(last.Index, last.Length);
    }

    // ---- The record of former values: profile, setting, former value or nothing, value set ----

    static readonly string[] Recorded = { "r_mode", "r_displayRefresh", "r_fullscreen", "r_aspectRatio", "logfile", Subtitles };
    sealed class Entry { public string Profile, Name, Was, Now; }
    static List<Entry> ReadRecord()
    {
        List<Entry> list = new List<Entry>();
        if (!File.Exists(RecordPath)) return list;
        string[] lines = File.ReadAllLines(RecordPath, Encoding.UTF8);
        if (lines.Length == 0 || lines[0] != RecordTitle)
            throw new IOException("COD-Ultrawide-COD2.txt is not this tool's file. Move it, then reopen the installer.");
        foreach (string line in lines.Skip(1))
        {
            string[] p = line.Split('\t');
            if (p.Length == 5 && Recorded.Contains(p[1]))
                list.Add(new Entry { Profile = p[0], Name = p[1], Was = p[2] == "had" ? p[3] : null, Now = p[4] });
        }
        return list;
    }
    static void WriteRecord(List<Entry> list)
    {
        if (list.Count == 0) { File.Delete(RecordPath); return; }
        StringBuilder text = new StringBuilder(RecordTitle + "\r\n");
        foreach (Entry e in list)
            text.Append(e.Profile + "\t" + e.Name + "\t" + (e.Was == null ? "none" : "had") + "\t" + e.Was + "\t" + e.Now + "\r\n");
        Swap(RecordPath, new UTF8Encoding(false).GetBytes(text.ToString()));
    }

    static void Swap(string path, byte[] bytes)
    {
        string temp = path + "." + Guid.NewGuid().ToString("N") + ".tmp";
        try
        {
            File.WriteAllBytes(temp, bytes);
            if (File.Exists(path)) File.Replace(temp, path, null); else File.Move(temp, path);
            if (!File.ReadAllBytes(path).SequenceEqual(bytes)) throw new IOException(Path.GetFileName(path) + " did not verify after writing.");
        }
        finally { if (File.Exists(path)) File.Delete(temp); }
    }

    static void CheckSettingsWritable()
    {
        ReadRecord();
        foreach (string config in Configs())
            Named("config.cfg of profile " + Profile(config), delegate
            {
                using (File.Open(config, FileMode.Open, FileAccess.ReadWrite, FileShare.None)) { }
            });
    }

    static void ApplySettings(int preset)
    {
        Mode mode = Pick(preset);
        Dictionary<string, string> want = Wanted(mode, preset);
        List<string> configs = Configs();
        List<Entry> record = ReadRecord();
        foreach (string path in configs)
        {
            string config = path, profile = Profile(path), text = Bytes.GetString(File.ReadAllBytes(path)), before = text;
            bool first = !record.Exists(e => e.Profile == profile);
            foreach (KeyValuePair<string, string> w in want)
            {
                string now = Value(text, w.Key);
                Entry known = record.Find(e => e.Profile == profile && e.Name == w.Key);
                if (Same(w.Key, now, w.Value)) continue; // already right: keep what is recorded, if anything
                if (known == null) record.Add(known = new Entry { Profile = profile, Name = w.Key, Was = now });
                else if (!Same(w.Key, now, known.Now)) known.Was = now; // the player changed it since
                known.Now = w.Value;
                text = SetValue(text, w.Key, w.Value);
            }
            if (text == before) continue;
            WriteRecord(record); // first, so undo always knows
            Named("config.cfg of profile " + profile, delegate
            {
                // A full copy too, in case the file is ever lost. Undo does not use it.
                if (first) Swap(config + ".before-ultrawide", Bytes.GetBytes(before));
                Swap(config, Bytes.GetBytes(text));
            });
        }
        // After a crash the game finds this file, which holds the number of its old process, and offers Safe Mode.
        // Safe Mode sets 640 x 480. The game is not running here, so the file is only a leftover.
        string marker = Path.Combine(Folder, "__CoD2SP_s");
        if (File.Exists(marker) && new FileInfo(marker).Length == 4)
            try { File.Delete(marker); } catch (IOException) { } catch (UnauthorizedAccessException) { }
        Report = configs.Count == 0
            ? "File patched. The game has no settings yet: start it once, create your profile and close it. Then reopen this window and click Set resolution."
            : mode == null
                ? "File patched, but Windows lists no such resolution for this display. Pick the size of your screen."
                : "Done. The game will start at " + mode.Width + " x " + mode.Height + ", " + mode.Rate + " Hz, fullscreen. Start the campaign from Steam. If the game offers Safe Mode or optimal settings, choose No.";
    }

    static void UndoSettings()
    {
        List<Entry> record = ReadRecord();
        int kept = 0;
        foreach (string path in Configs())
        {
            string config = path, profile = Profile(path), text = Bytes.GetString(File.ReadAllBytes(path)), before = text;
            foreach (Entry e in record.Where(x => x.Profile == profile))
            {
                string now = Value(text, e.Name);
                if (now == null) continue;
                if (!Same(e.Name, now, e.Now)) { if (now != e.Was) kept++; continue; } // changed since, so it is the player's own choice
                text = e.Was == null ? RemoveLine(text, e.Name) : SetValue(text, e.Name, e.Was);
            }
            if (text != before) Named("config.cfg of profile " + profile, delegate { Swap(config, Bytes.GetBytes(text)); });
        }
        WriteRecord(new List<Entry>());
        Report = "Original file restored. Display settings are back to their former values." +
            (kept > 0 ? " Settings you changed yourself were kept." : "") + " Key binds and other settings were not touched.";
    }

    // Settings left to undo although the game file is already original.
    internal static bool HasRecord { get { return File.Exists(RecordPath); } }

    // Empty when every profile has the settings for this preset, otherwise the text for the button.
    internal static string SettingsToDo(int preset)
    {
        List<string> configs = Configs();
        if (configs.Count == 0) return "";
        Dictionary<string, string> want = Wanted(Pick(preset), preset);
        foreach (KeyValuePair<string, string> w in want.Where(x => x.Key != "logfile" && x.Key != "r_displayRefresh" && x.Key != Subtitles)) // the rate can be chosen in the game
            foreach (string config in configs)
                if (Value(Bytes.GetString(File.ReadAllBytes(config)), w.Key) != w.Value) return "Set resolution";
        // Test build 2 did not set the subtitles. Once set, a different number is the player's choice, or the game's.
        List<Entry> record = ReadRecord();
        foreach (string config in configs)
            if (!Same(Subtitles, Value(Bytes.GetString(File.ReadAllBytes(config)), Subtitles), want[Subtitles]) &&
                !record.Exists(e => e.Profile == Profile(config) && e.Name == Subtitles && Same(Subtitles, e.Now, want[Subtitles]))) return "Update patch";
        return "";
    }
}
