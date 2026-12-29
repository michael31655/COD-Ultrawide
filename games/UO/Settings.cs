using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Runtime.InteropServices;
using System.Security.Cryptography;
using System.Text;
using System.Text.RegularExpressions;
using Microsoft.Win32;

internal sealed class Settings
{
    const string LayersKey = @"Software\Microsoft\Windows NT\CurrentVersion\AppCompatFlags\Layers", Flag = "HIGHDPIAWARE";
    static readonly Encoding Bytes = Encoding.GetEncoding(28591);
    static readonly string[,] GameDefaults = { { "r_mode", "3" }, { "r_customwidth", "1600" }, { "r_customheight", "1024" }, { "r_fullscreen", "1" }, { "r_ignorehwgamma", "0" }, { Pool, "128" } };
    const string Pool = "com_hunkmegs", View = "cg_fov";
    internal const int FovKeep = -1, FovOff = 0, FovLow = 65, FovHigh = 105, FovGame = 80;
    const int PoolSize = 256, OldRecord = 5;

    static bool Enough(string pool) { int n; return int.TryParse(pool, out n) && n >= PoolSize; }

    internal static Func<string, string> ReadLayer = delegate(string exe)
    {
        using (RegistryKey key = Registry.CurrentUser.OpenSubKey(LayersKey)) return key == null ? null : key.GetValue(exe) as string;
    };
    internal static Action<string, string> WriteLayer = delegate(string exe, string value)
    {
        using (RegistryKey key = Registry.CurrentUser.CreateSubKey(LayersKey))
            if (value == null) key.DeleteValue(exe, false); else key.SetValue(exe, value, RegistryValueKind.String);
    };
    internal static Func<bool> ScalingInUse = delegate { int w, h, seen; Desktop(out w, out h, out seen); return seen != 0 && seen != w; };

    [DllImport("user32")] static extern IntPtr GetDC(IntPtr window);
    [DllImport("user32")] static extern int ReleaseDC(IntPtr window, IntPtr dc);
    [DllImport("gdi32")] static extern int GetDeviceCaps(IntPtr dc, int index);

    internal static void Desktop(out int width, out int height, out int seen)
    {
        IntPtr dc = GetDC(IntPtr.Zero);
        width = GetDeviceCaps(dc, 118); height = GetDeviceCaps(dc, 117); seen = GetDeviceCaps(dc, 8) * 96 / GetDeviceCaps(dc, 88);
        ReleaseDC(IntPtr.Zero, dc);
    }

    sealed class Item { public string Name, Old, Ours; }

    readonly string config, record, exe, name;

    internal Settings(string config, string exe, string record)
    {
        this.config = config; this.exe = exe; this.record = record; name = Path.GetFileName(config);
    }

    internal bool Recorded { get { return File.Exists(record); } }
    internal bool ConfigExists { get { return File.Exists(config); } }
    internal string BackupPath { get { return config + ".before-ultrawide"; } }

    static Match Find(string text, string cvar)
    {
        Match last = Match.Empty;
        foreach (Match m in Regex.Matches(text, "^[ \\t]*set[a-z]?[ \\t]+" + cvar + "[ \\t]+(?:\"(?<v>[^\"\\r\\n]*)\"|(?<v>[^\\s\"]+))[^\\r\\n]*(\\r?\\n|$)",
            RegexOptions.Multiline | RegexOptions.IgnoreCase)) last = m;
        return last;
    }

    static string Get(string text, string cvar) { Match m = Find(text, cvar); return m.Success ? m.Groups["v"].Value : null; }

    static string Put(string text, string cvar, string value)
    {
        Match m = Find(text, cvar);
        if (value == null) return m.Success ? text.Remove(m.Index, m.Length) : text;
        if (m.Success) { Group v = m.Groups["v"]; return text.Substring(0, v.Index) + value + text.Substring(v.Index + v.Length); }
        string line = text.Contains("\r\n") ? "\r\n" : "\n";
        return text + (text.Length == 0 || text.EndsWith("\n") ? "" : line) + "seta " + cvar + " \"" + value + "\"" + line;
    }

    static List<Item> Wanted(int width, int height, bool borderless)
    {
        List<Item> list = new List<Item>();
        string[] values = { "-1", width.ToString(), height.ToString(), borderless ? "0" : "1", "1", PoolSize.ToString() };
        for (int i = 0; i < values.Length; i++) list.Add(new Item { Name = GameDefaults[i, 0], Old = GameDefaults[i, 1], Ours = values[i] });
        return list;
    }

    static bool FovFits(int fov) { return fov >= FovLow && fov <= FovHigh; }

    internal string FovText { get { return ConfigExists ? Get(Bytes.GetString(File.ReadAllBytes(config)), View) : null; } }

    internal int FovRecorded
    {
        get
        {
            Item known = ReadRecord().Find(delegate(Item k) { return k.Name == View; });
            int fov;
            return known != null && int.TryParse(known.Ours, NumberStyles.None, CultureInfo.InvariantCulture, out fov) && FovFits(fov) ? fov : FovOff;
        }
    }

    internal bool FovChangedInGame { get { int ours = FovRecorded; return ours != FovOff && ConfigExists && FovText != Number(ours); } }

    static int Whole(string text)
    {
        double now;
        if (text == null || !double.TryParse(text, NumberStyles.Float, CultureInfo.InvariantCulture, out now) || double.IsNaN(now)) now = FovGame;
        return (int)Math.Round(Math.Max(FovLow, Math.Min(FovHigh, now)), MidpointRounding.AwayFromZero);
    }

    internal int FovNow { get { return Whole(FovText); } }

    internal int FovFormer
    {
        get
        {
            Item known = ReadRecord().Find(delegate(Item k) { return k.Name == View; });
            return known != null ? Whole(known.Old) : FovNow;
        }
    }

    static string Number(int value) { return value.ToString(CultureInfo.InvariantCulture); }

    static bool HasFlag(string layer) { return layer != null && Array.IndexOf(layer.ToUpperInvariant().Split(' '), Flag) >= 0; }

    internal bool InPlace(int width, int height, bool borderless)
    {
        if (!Recorded || (ScalingInUse() && !HasFlag(ReadLayer(exe)))) return false;
        if (!ConfigExists) return true;
        string text = Bytes.GetString(File.ReadAllBytes(config));
        foreach (Item i in Wanted(width, height, borderless))
            if (i.Name == Pool ? !Enough(Get(text, i.Name)) : i.Name != "r_ignorehwgamma" && Get(text, i.Name) != i.Ours) return false;
        return true;
    }

    internal void Check()
    {
        if (Directory.Exists(config) || Directory.Exists(record) || Directory.Exists(BackupPath))
            throw new IOException("A folder is using the name of a settings file. Nothing was changed.");
        ReadRecord();
        if (!ConfigExists) return;
        if ((File.GetAttributes(config) & (FileAttributes.ReadOnly | FileAttributes.ReparsePoint)) != 0)
            throw new IOException(name + " is read-only or a link. Clear Read-only in its Properties, then try again. Nothing was changed.");
        try { using (File.Open(config, FileMode.Open, FileAccess.ReadWrite, FileShare.None)) { } }
        catch (Exception ex)
        {
            if (!(ex is IOException) && !(ex is UnauthorizedAccessException)) throw;
            throw new IOException("Windows would not open " + name + " for changes. Close the game and any editor, then try again. Nothing was changed.");
        }
        if (new FileInfo(config).Length > 1048576) throw new IOException(name + " is not a normal settings file. Nothing was changed.");
    }

    internal void Apply(int width, int height, bool borderless) { Apply(width, height, borderless, FovKeep); }

    internal void Apply(int width, int height, bool borderless, int fov)
    {
        if (fov != FovKeep && fov != FovOff && !FovFits(fov)) throw new ArgumentOutOfRangeException("fov");
        Check();
        List<Item> before = ReadRecord(), items = Wanted(width, height, borderless);
        Item view = before.Find(delegate(Item k) { return k.Name == View; });
        if (FovFits(fov) && ConfigExists) items.Add(new Item { Name = View, Old = Number(FovGame), Ours = Number(fov) });
        byte[] recordBytes = Recorded ? File.ReadAllBytes(record) : null, configBytes = ConfigExists ? File.ReadAllBytes(config) : null;
        string text = configBytes == null ? null : Bytes.GetString(configBytes), layer = ReadLayer(exe);
        foreach (Item i in items)
        {
            Item known = before.Find(delegate(Item k) { return k.Name == i.Name; });
            string now = text == null ? null : Get(text, i.Name);
            if (known != null && (text == null || now == known.Ours)) i.Old = known.Old;
            else if (text != null) i.Old = now;
        }
        if (text != null) items.RemoveAll(delegate(Item i) { return i.Name == Pool && i.Old == Get(text, Pool) && Enough(i.Old); });
        bool giveBack = fov == FovOff && view != null && text != null && Get(text, View) == view.Ours;
        if (fov == FovKeep && view != null) items.Add(view);
        Item dpi = before.Find(delegate(Item k) { return k.Name == "layer"; });
        if (dpi != null && layer != dpi.Ours) dpi = null;
        if (dpi == null && ScalingInUse() && !HasFlag(layer))
            dpi = new Item { Name = "layer", Old = layer, Ours = (string.IsNullOrEmpty(layer) ? "~" : Regex.Replace(layer, @" (DPIUNAWARE|GDIDPISCALING)\b", "", RegexOptions.IgnoreCase)) + " " + Flag };
        if (dpi != null) items.Add(dpi);

        try
        {
            if (configBytes != null && !File.Exists(BackupPath)) Write(BackupPath, configBytes);
            WriteRecord(items);
            if (text != null)
            {
                if (giveBack) text = Put(text, View, view.Old);
                foreach (Item i in items) if (i.Name != "layer" && (i.Name != View || fov != FovKeep)) text = Put(text, i.Name, i.Ours);
                Write(config, Bytes.GetBytes(text));
            }
            if (dpi != null && layer != dpi.Ours) WriteLayer(exe, dpi.Ours);
        }
        catch (Exception)
        {
            try
            {
                if (configBytes != null) Write(config, configBytes);
                if (recordBytes != null) Write(record, recordBytes); else File.Delete(record);
            }
            catch (IOException) { }
            catch (UnauthorizedAccessException) { }
            throw;
        }
    }

    internal void Undo()
    {
        if (!Recorded) return;
        Check();
        List<Item> items = ReadRecord();
        if (ConfigExists)
        {
            string text = Bytes.GetString(File.ReadAllBytes(config)), old = text;
            foreach (Item i in items) if (i.Name != "layer" && Get(text, i.Name) == i.Ours) text = Put(text, i.Name, i.Old);
            if (text != old) Write(config, Bytes.GetBytes(text));
        }
        Item dpi = items.Find(delegate(Item k) { return k.Name == "layer"; });
        if (dpi != null)
        {
            string now = ReadLayer(exe);
            if (now == dpi.Ours) WriteLayer(exe, dpi.Old);
            else if (HasFlag(now))
            {
                string rest = Regex.Replace(now, " ?" + Flag + @"\b", "", RegexOptions.IgnoreCase).Trim();
                WriteLayer(exe, rest.Length == 0 || rest == "~" ? null : rest);
            }
        }
        File.Delete(record);
    }

    List<Item> ReadRecord()
    {
        List<Item> list = new List<Item>();
        if (!Recorded) return list;
        string[] lines = File.ReadAllLines(record, Encoding.UTF8);
        for (int i = 1; i < lines.Length; i++)
        {
            string[] p = lines[i].Split('\t');
            if (p.Length != 3 || p[1].Length == 0 || (p[1][0] != '=' && p[1] != "none")) { list.Clear(); break; }
            list.Add(new Item { Name = p[0], Old = p[1] == "none" ? null : p[1].Substring(1), Ours = p[2] });
        }
        if (list.Count < OldRecord)
            throw new IOException(Path.GetFileName(record) + " is damaged. Your old settings are in " + Path.GetFileName(BackupPath) + ". Move the damaged file away and try again.");
        return list;
    }

    void WriteRecord(List<Item> items)
    {
        StringBuilder text = new StringBuilder("Settings changed by the COD Ultrawide installer. Keep this file: Remove mod needs it.\r\n");
        foreach (Item i in items) text.Append(i.Name + "\t" + (i.Old == null ? "none" : "=" + i.Old) + "\t" + i.Ours + "\r\n");
        Write(record, new UTF8Encoding(false).GetBytes(text.ToString()));
    }

    static void Write(string path, byte[] bytes)
    {
        string temp = path + "." + Guid.NewGuid().ToString("N") + ".tmp";
        try
        {
            using (FileStream s = new FileStream(temp, FileMode.CreateNew, FileAccess.Write, FileShare.None)) { s.Write(bytes, 0, bytes.Length); s.Flush(true); }
            if (File.Exists(path)) File.Replace(temp, path, null); else File.Move(temp, path);
        }
        finally { if (File.Exists(temp) && File.Exists(path)) File.Delete(temp); }
        using (SHA256 sha = SHA256.Create())
            if (BitConverter.ToString(sha.ComputeHash(File.ReadAllBytes(path))) != BitConverter.ToString(sha.ComputeHash(bytes)))
                throw new IOException(Path.GetFileName(path) + " did not verify after writing.");
    }
}
