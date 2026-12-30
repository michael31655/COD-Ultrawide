using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Runtime.InteropServices;
using System.Text;
using System.Text.RegularExpressions;

internal static class WindowMode
{
#if MW2 || MW3 || GHOSTS
#if MW2
    static readonly string[] Programs = { "iw4sp" };
#elif MW3
    static readonly string[] Programs = { "iw5sp" };
#else
    static readonly string[] Programs = { "iw6sp64_ship" };
#endif
    static readonly string[] On_ = { "r_displayMode", "windowed (no border)" }, Off = { "r_displayMode", "fullscreen" };
    const string SizeName = "r_mode";
    static readonly bool Strips = false;
#elif AW
    static readonly string[] Programs = { "s1_sp64_ship", "s1_mp64_ship" };
    static readonly string[] On_ = { "r_fullscreen", "1", "r_fullscreenWindow", "1" }, Off = { "r_fullscreen", "1", "r_fullscreenWindow", "0" };
    const string SizeName = "r_mode";
    static readonly bool Strips = false;
#elif BO3
    static readonly string[] Programs = { "BlackOps3" };
    static readonly string[] On_ = { "FullScreenMode", "2" }, Off = { "FullScreenMode", "1" };
    const string SizeName = "WindowSize";
    static readonly bool Strips = false;
#else
#if COD4
    static readonly string[] Programs = { "iw3sp" };
#elif WAW
    static readonly string[] Programs = { "CoDWaW" };
#else
    static readonly string[] Programs = { "BlackOps", "BlackOpsMP" };
#endif
    static readonly string[] On_ = { "r_fullscreen", "0" }, Off = { "r_fullscreen", "1" };
    const string SizeName = "r_mode";
    static readonly bool Strips = true;
#endif
    static readonly string[] Place = { "vid_xpos", "0", "vid_ypos", "0" };
    const string Layer = "display scaling";
    const string Head = "Screen mode before the COD Ultrawide installer changed it. Keep this file: the installer needs it to put it back.";
    static readonly Encoding Bytes = Encoding.GetEncoding(28591);
    static readonly string Folder = Path.GetDirectoryName(typeof(WindowMode).Assembly.Location);
    static readonly string Record = Path.Combine(Folder, "COD-Ultrawide-Borderless.txt");

    [DllImport("user32")] static extern IntPtr GetDC(IntPtr window);
    [DllImport("user32")] static extern int ReleaseDC(IntPtr window, IntPtr dc);
    [DllImport("gdi32")] static extern int GetDeviceCaps(IntPtr dc, int index);

    internal static Func<string> Screen = delegate
    {
        IntPtr dc = GetDC(IntPtr.Zero);
        string size = GetDeviceCaps(dc, 118) + "x" + GetDeviceCaps(dc, 117);
        ReleaseDC(IntPtr.Zero, dc);
        return size;
    };

#if WAW
    internal static string Profiles = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData), "Activision", "CoDWaW", "players", "profiles");
#elif COD4
    internal static string Profiles = Path.Combine(Folder, "players", "profiles");
#endif

    static List<string> Files()
    {
#if WAW || COD4
        return !Directory.Exists(Profiles) ? new List<string>()
            : Directory.GetDirectories(Profiles).Select(f => Path.Combine(f, "config.cfg")).Where(File.Exists).ToList();
#else
#if MW2 || BO1
        string file = Path.Combine(Folder, "players", "config.cfg");
#elif BO3
        string file = Path.Combine(Folder, "players", "config.ini");
#else
        string file = Path.Combine(Folder, "players2", "config.cfg");
#endif
        return File.Exists(file) ? new List<string> { file } : new List<string>();
#endif
    }

    static string Key(string file) { return Path.GetFileName(Path.GetDirectoryName(file)); }

    static Match Find(string text, string name)
    {
#if BO3
        string start = "^[ \\t]*" + name + "[ \\t]*=[ \\t]*";
#else
        string start = "^[ \\t]*seta?[ \\t]+" + name + "[ \\t]+";
#endif
        Match last = Match.Empty;
        foreach (Match m in Regex.Matches(text, start + "\"(?<v>[^\"\\r\\n]*)\"[^\\r\\n]*(\\r?\\n|$)", RegexOptions.Multiline | RegexOptions.IgnoreCase | RegexOptions.CultureInvariant)) last = m;
        return last;
    }

    static string Get(string text, string name)
    {
        Match m = Find(text, name);
        return m.Success ? m.Groups["v"].Value : null;
    }

    static string Put(string text, string name, string value)
    {
        Match m = Find(text, name);
        if (value == null) return m.Success ? text.Remove(m.Index, m.Length) : text;
        if (m.Success) { Group v = m.Groups["v"]; return text.Substring(0, v.Index) + value + text.Substring(v.Index + v.Length); }
#if BO3
        throw new IOException("config.ini has no line for " + name + ". Start the game once, close it and try again.");
#else
        string line = text.Contains("\r\n") ? "\r\n" : "\n";
        return text + (text.Length == 0 || text.EndsWith("\n") ? "" : line) + "seta " + name + " \"" + value + "\"" + line;
#endif
    }

    static string Read(string file)
    {
        if (new FileInfo(file).Length > 1048576) throw new IOException(Path.GetFileName(file) + " is not a normal settings file. Nothing was changed.");
        return Bytes.GetString(File.ReadAllBytes(file));
    }

    internal static bool Ready
    {
        get
        {
            try
            {
                List<string> files = Files();
#if BO3
                return files.Count != 0 && Get(Read(files[0]), "FullScreenMode") != null && Get(Read(files[0]), SizeName) != null;
#else
                return files.Count != 0;
#endif
            }
            catch (IOException) { return false; }
            catch (UnauthorizedAccessException) { return false; }
        }
    }

    internal static bool On
    {
        get
        {
            try { return Ready && (!Strips || Left) && !(Left && Scaling.ToDo) && Files().All(f => Holds(Read(f), On_)); }
            catch (IOException) { return false; }
            catch (UnauthorizedAccessException) { return false; }
        }
    }

    internal static bool Left { get { return File.Exists(Record); } }

    static bool Holds(string text, string[] values)
    {
        for (int i = 0; i < values.Length; i += 2) if (Get(text, values[i]) != values[i + 1]) return false;
        return true;
    }

    sealed class Entry { public string Key, Name, Was, Now; }

    static List<Entry> ReadRecord()
    {
        List<Entry> list = new List<Entry>();
        if (Directory.Exists(Record)) throw new IOException("A folder is using the name " + Path.GetFileName(Record) + ". Nothing was changed.");
        if (!File.Exists(Record)) return list;
        string[] lines = File.ReadAllLines(Record, Encoding.UTF8);
        bool good = lines.Length != 0 && lines[0] == Head;
        foreach (string line in lines.Skip(1))
        {
            string[] p = line.Split('\t');
            if (!(good = good && p.Length == 5 && (p[2] == "had" || p[2] == "none"))) break;
            list.Add(new Entry { Key = p[0], Name = p[1], Was = p[2] == "had" ? p[3] : null, Now = p[4] });
        }
        if (!good) throw new IOException(Path.GetFileName(Record) + " is damaged. Move it away, then try again.");
        return list;
    }

    internal static void Check()
    {
        ReadRecord();
        foreach (string file in Files())
        {
            if ((File.GetAttributes(file) & (FileAttributes.ReadOnly | FileAttributes.ReparsePoint)) != 0)
                throw new IOException(Path.GetFileName(file) + " is read-only or a link. Clear Read-only in its Properties, then try again. Nothing was changed.");
            try { using (File.Open(file, FileMode.Open, FileAccess.ReadWrite, FileShare.None)) { } }
            catch (Exception ex)
            {
                if (!(ex is IOException) && !(ex is UnauthorizedAccessException)) throw;
                throw new IOException("Windows would not open " + Path.GetFileName(file) + " for changes. Close the game and any editor, then try again. Nothing was changed.");
            }
            Read(file);
        }
    }

    static void Write(string path, byte[] bytes)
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

    internal static bool Set(bool on)
    {
        bool scaled = false;
        Check();
        Safely(delegate
        {
            PutBack();
            if (on != On) scaled = Apply(on);
        });
        return scaled;
    }

    internal static void Undo()
    {
        if (!Left) return;
        foreach (string program in Programs) if (Running.Named(program)) throw new IOException("Close the game before making changes.");
        Check();
        Safely(PutBack);
    }

    static void Safely(Action work)
    {
        Dictionary<string, byte[]> before = Files().ToDictionary(f => f, f => File.ReadAllBytes(f));
        byte[] record = Left ? File.ReadAllBytes(Record) : null;
        string layer = Scaling.Now;
        try { work(); }
        catch (Exception)
        {
            try
            {
                foreach (KeyValuePair<string, byte[]> f in before) if (!File.ReadAllBytes(f.Key).SequenceEqual(f.Value)) Write(f.Key, f.Value);
                if (record != null) Write(Record, record); else File.Delete(Record);
                if (Scaling.Now != layer) Scaling.Set(layer);
            }
            catch (IOException) { }
            catch (UnauthorizedAccessException) { }
            throw;
        }
    }

    static void PutBack()
    {
        List<Entry> list = ReadRecord();
        foreach (string file in Files())
        {
            string text = Read(file), old = text;
            foreach (Entry e in list) if (e.Key == Key(file) && Get(text, e.Name) == e.Now) text = Put(text, e.Name, e.Was);
            if (text != old) Write(file, Bytes.GetBytes(text));
        }
        foreach (Entry e in list) if (e.Name == Layer) Scaling.PutBack(e.Was, e.Now);
        File.Delete(Record);
    }

    static bool Apply(bool on)
    {
        List<string> want = new List<string>(on ? On_ : Off);
        if (on)
        {
            want.AddRange(new[] { SizeName, Screen() });
#if !BO3 && !AW
            want.AddRange(Place);
#endif
        }
        StringBuilder record = new StringBuilder(Head + "\r\n");
        Dictionary<string, string> texts = new Dictionary<string, string>();
        foreach (string file in Files())
        {
            string text = Read(file);
            bool lost = on && Strips && Holds(text, want.ToArray());
            if (lost) record.Append(Key(file) + "\t" + On_[0] + "\thad\t" + Off[1] + "\t" + On_[1] + "\r\n");
            for (int i = 0; i < want.Count; i += 2)
            {
                string now = Get(text, want[i]);
                if (now == want[i + 1]) continue;
                record.Append(Key(file) + "\t" + want[i] + "\t" + (now == null ? "none" : "had") + "\t" + now + "\t" + want[i + 1] + "\r\n");
                text = Put(text, want[i], want[i + 1]);
            }
            texts[file] = text;
        }
        bool scaled = on && Scaling.ToDo;
        string layer = scaled ? Scaling.Wanted : null;
        if (scaled) record.Append("-\t" + Layer + "\t" + (Scaling.Now == null ? "none" : "had") + "\t" + Scaling.Now + "\t" + layer + "\r\n");
        Write(Record, new UTF8Encoding(false).GetBytes(record.ToString()));
        foreach (KeyValuePair<string, string> f in texts) Write(f.Key, Bytes.GetBytes(f.Value));
        if (scaled) Scaling.Set(layer);
        return scaled;
    }
}
