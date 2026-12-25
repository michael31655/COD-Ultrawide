// TEST BUILD 5, confirmed in game in short tests at 5120 x 1440. Changes two campaign files of Call of Duty (2003): cgamex86.dll (HUD and
// field of view) and uix86.dll (menus, video mode, log). Both are first copied to .bak. Settings.cs sets
// the resolution in Main\config.cfg and turns off Windows scaling for CoDSP.exe. CoDSP.exe, multiplayer and
// United Offensive files are never opened for writing. Compile with build.ps1 in this folder.
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Security.Cryptography;

[assembly: System.Reflection.AssemblyTitle("Call of Duty Ultrawide - test")]
[assembly: System.Reflection.AssemblyProduct("COD Ultrawide - Call of Duty (2003, test build)")]
[assembly: System.Reflection.AssemblyDescription("Test build for the Steam version, campaign only.")]
[assembly: System.Reflection.AssemblyVersion("0.2.0.0")]

internal static partial class Game
{
    static readonly string Folder = Path.GetDirectoryName(typeof(Game).Assembly.Location);
    static readonly GameFile[] Files = { new GameFile("cgamex86"), new GameFile("uix86") };

    // Read by the shared menu.
    internal static bool SteamMode { get { return true; } }
    internal static bool OldPatch { get { return false; } }
    internal static bool RestoreOnly { get; private set; }
    // The files are fine, but the game's size or window mode is not the installed one any more.
    internal static bool SettingsChanged { get; private set; }
    internal static bool Borderless { get; private set; }
    static readonly Settings Setup = new Settings(Path.Combine(Folder, "Main\\config.cfg"), Path.Combine(Folder, "CoDSP.exe"), Path.Combine(Folder, "COD-Ultrawide-COD1.settings"));
    // Our change is there, but incomplete, damaged or from another test build.
    internal static bool Outdated { get; private set; }
    internal static string BackupName { get { return "cgamex86.dll.bak, uix86.dll.bak"; } }
    // The size of the main screen if it is in the list, otherwise 5120 x 1440.
    internal static int Preferred()
    {
        int w, h, seen; Settings.Desktop(out w, out h, out seen);
        int i = Array.FindIndex(Choices, delegate(Preset p) { return p.Width == w && p.Height == h; });
        return i < 0 ? Choices.Length - 1 : i;
    }

    internal static string Size(int i) { return Choices[i].Width + " x " + Choices[i].Height; }

    static string Hash(byte[] bytes)
    {
        using (SHA256 sha = SHA256.Create()) return BitConverter.ToString(sha.ComputeHash(bytes)).Replace("-", "");
    }

    enum State { Missing, Stock, Ours, Damaged, Unknown }

    sealed class GameFile
    {
        public readonly string Name, Target, Backup;
        readonly string stock, patched;
        readonly byte[] data;
        readonly int stockSize, tailSize, changes, place, relocFrom, relocTo, relocSize;
        public State Now;
        public int Preset;
        public bool Borderless;
        public bool HoldsPreset { get { return place >= 0; } }
        public byte[] Bytes;

        public GameFile(string name)
        {
            Name = name + ".dll"; Target = Path.Combine(Folder, Name); Backup = Target + ".bak";
            using (Stream s = typeof(Game).Assembly.GetManifestResourceStream(name + ".patch"))
            using (MemoryStream copy = new MemoryStream()) { s.CopyTo(copy); data = copy.ToArray(); }
            stock = BitConverter.ToString(data, 4, 32).Replace("-", "");
            patched = BitConverter.ToString(data, 36, 32).Replace("-", "");
            relocFrom = BitConverter.ToInt32(data, 68); relocTo = BitConverter.ToInt32(data, 72); relocSize = BitConverter.ToInt32(data, 76);
            stockSize = BitConverter.ToInt32(data, 80); tailSize = BitConverter.ToInt32(data, 84); changes = BitConverter.ToInt32(data, 88); place = BitConverter.ToInt32(data, 92);
        }

        // The stock file with our changes. The menu DLL also holds the chosen size and window mode.
        public byte[] Patch(byte[] original, int selection, bool borderless)
        {
            byte[] result = new byte[stockSize + tailSize];
            original.CopyTo(result, 0);
            Array.Copy(data, data.Length - tailSize, result, stockSize, tailSize);
            Array.Copy(original, relocFrom, result, relocTo, relocSize);
            int at = 96;
            for (int i = 0; i < changes; i++)
            {
                int offset = BitConverter.ToInt32(data, at), length = BitConverter.ToInt32(data, at + 4);
                Array.Copy(data, at + 8, result, offset, length);
                at += 8 + length;
            }
            if (Hash(result) != patched) throw new IOException(Name + " did not come out as expected. No changes made.");
            if (place >= 0)
            {
                BitConverter.GetBytes(Choices[selection].Width).CopyTo(result, place);
                BitConverter.GetBytes(Choices[selection].Height).CopyTo(result, place + 4);
                BitConverter.GetBytes(borderless ? 1 : 0).CopyTo(result, place + 8);
            }
            return result;
        }

        public void Inspect()
        {
            Preset = -1; Bytes = null; Now = State.Missing;
            FileInfo info = new FileInfo(Target);
            if (!info.Exists) return;
            if ((info.Attributes & FileAttributes.ReparsePoint) != 0)
                throw new IOException("Use the actual game files in this folder. File links are unsupported.");
            Now = State.Unknown;
            if (info.Length > 4194304) return;
            Bytes = File.ReadAllBytes(Target);
            if (Hash(Bytes) == stock) { Now = State.Stock; return; }
            if (Bytes.Length == stockSize + tailSize)
            {
                if (place < 0 && Hash(Bytes) == patched) { Now = State.Ours; return; }
                if (place >= 0)
                {
                    int w = BitConverter.ToInt32(Bytes, place), h = BitConverter.ToInt32(Bytes, place + 4), b = BitConverter.ToInt32(Bytes, place + 8);
                    int value = Array.FindIndex(Choices, delegate(Preset p) { return p.Width == w && p.Height == h; });
                    byte[] plain = (byte[])Bytes.Clone();
                    Array.Clear(plain, place, 12);
                    if (value >= 0 && (b == 0 || b == 1) && Hash(plain) == patched) { Now = State.Ours; Preset = value; Borderless = b == 1; return; }
                }
            }
            // Our section name in the file header: another test build, or a damaged one.
            string head = System.Text.Encoding.GetEncoding(28591).GetString(Bytes, 0, Math.Min(4096, Bytes.Length));
            if (head.Contains(".uwcode")) Now = State.Damaged;
        }

        public bool BackupExists()
        {
            if (Directory.Exists(Backup)) throw new IOException("A folder is using the name " + Name + ".bak. Move it, then reopen the installer.");
            return File.Exists(Backup);
        }

        public byte[] Original()
        {
            if (!BackupExists())
                throw new IOException("The backup " + Name + ".bak is missing. Put it back, or let Steam verify the game files.");
            byte[] bytes = new FileInfo(Backup).Length == stockSize ? File.ReadAllBytes(Backup) : new byte[0];
            if (Hash(bytes) != stock) throw new IOException(Name + ".bak is not the original game file. Nothing was changed. Move it away or let Steam verify the game files.");
            return bytes;
        }

        // Makes the backup from a verified stock file. An existing file is never overwritten.
        public void Save()
        {
            if (BackupExists()) { Original(); return; }
            if (Now != State.Stock) Original();
            Publish(Bytes, Backup, false);
        }

        public void Write(byte[] bytes) { Publish(bytes, Target, true); }
    }

    // ---- Menu actions ----

    internal static int Detect()
    {
        RestoreOnly = Outdated = SettingsChanged = Borderless = false;
        int ours = 0, stock = 0, preset = -1; bool same = true; string odd = null;
        foreach (GameFile f in Files)
        {
            f.Inspect();
            if (f.Now == State.Stock) stock++;
            else if (f.Now == State.Ours || f.Now == State.Damaged)
            {
                ours++;
                if (f.Now == State.Damaged) same = false;
                else if (f.HoldsPreset) { preset = f.Preset; Borderless = f.Borderless; }
            }
            else if (odd == null) odd = f.Name;
        }
        if (odd != null && ours == 0)
        {
            foreach (GameFile f in Files)
                if (f.Now == State.Missing) throw new IOException("Place COD1-test-installer.exe in the Call of Duty folder, beside cgamex86.dll and uix86.dll, then reopen it.");
            throw new IOException("Unknown version or modification of " + odd + ". Only the current Steam version is supported. Nothing was changed.");
        }
        if (stock == Files.Length)
        {
            if (!Setup.Recorded) return -1;
            Outdated = true; // Steam put the game files back, but our settings are still there
            return Preferred();
        }
        RestoreOnly = odd != null;
        Outdated = !same || ours != Files.Length;
        if (preset < 0) return Preferred();
        SettingsChanged = !Outdated && !RestoreOnly && !Setup.InPlace(Choices[preset].Width, Choices[preset].Height, Borderless);
        return preset;
    }

    // Read-only. Never makes a backup just by opening the window.
    internal static bool CheckBackup(int current)
    {
        bool all = true;
        foreach (GameFile f in Files)
            if (f.BackupExists()) f.Original();
            else if (f.Now == State.Ours || f.Now == State.Damaged) f.Original(); // says that it is missing
            else all = false;
        return all;
    }

    internal static bool ConfigExists { get { return Setup.ConfigExists; } }

    internal static void Change(int expected, int selection, bool borderless)
    {
        if (selection < -1 || selection >= Choices.Length) throw new ArgumentOutOfRangeException("selection");
        if (Process.GetProcessesByName("CoDSP").Length != 0) throw new IOException("Close Call of Duty before making changes.");
        if (Detect() != expected) throw new IOException("The game folder changed. Reopen the installer.");
        if (RestoreOnly && selection >= 0) throw new IOException("Only Remove mod is available for this version of the game.");

        Setup.Check();
        // Everything is read, checked and backed up before the first game file changes.
        List<GameFile> todo = new List<GameFile>();
        List<byte[]> wanted = new List<byte[]>(), before = new List<byte[]>();
        foreach (GameFile f in Files)
        {
            bool ours = f.Now == State.Ours || f.Now == State.Damaged;
            if (selection < 0 && !ours) continue;
            f.Save();
            byte[] original = f.Original();
            todo.Add(f); before.Add(f.Bytes); wanted.Add(selection < 0 ? original : f.Patch(original, selection, borderless));
        }
        int done = 0;
        try
        {
            for (; done < todo.Count; done++) todo[done].Write(wanted[done]);
            if (selection < 0) Setup.Undo(); else Setup.Apply(Choices[selection].Width, Choices[selection].Height, borderless);
        }
        catch (Exception ex)
        {
            // All or nothing: put back what was already changed if a later step fails.
            for (int i = done - 1; i >= 0; i--)
                try { todo[i].Write(before[i]); }
                catch (Exception) { throw new IOException(ex.Message + " " + todo[i].Name + " was already changed. Reopen the installer and click Update mod or Remove mod."); }
            throw;
        }
        int now = -1;
        try { now = Detect(); } catch (IOException) { if (selection >= 0) throw; return; } // an unknown file is left alone
        if (now != selection || Outdated || SettingsChanged) throw new IOException("The change did not verify. Reopen the installer.");
    }

    // Writes a complete, verified file beside the target, then swaps it in.
    static void Publish(byte[] bytes, string path, bool replace)
    {
        string wanted = Hash(bytes), temp = path + "." + Guid.NewGuid().ToString("N") + ".tmp", name = Path.GetFileName(path);
        bool created = false, keep = false;
        try
        {
            using (FileStream stream = new FileStream(temp, FileMode.CreateNew, FileAccess.Write, FileShare.None))
            {
                created = true;
                stream.Write(bytes, 0, bytes.Length);
                stream.Flush(true);
            }
            if (Hash(File.ReadAllBytes(temp)) != wanted) throw new IOException("Temporary file did not pass verification. No changes made.");
            if (!replace) File.Move(temp, path); // never overwrites
            else
                try { File.Replace(temp, path, null); }
                catch (IOException)
                {
                    // Windows can fail after taking the old file away. Finish the swap in that case.
                    if (File.Exists(path)) throw;
                    keep = true;
                    try { File.Move(temp, path); }
                    catch (Exception) { throw new IOException("Windows stopped halfway. Rename " + Path.GetFileName(temp) + " in this folder to " + name + "."); }
                }
            created = false;
        }
        catch (UnauthorizedAccessException) { throw Blocked(name); }
        catch (IOException ex)
        {
            int code = System.Runtime.InteropServices.Marshal.GetHRForException(ex) & 0xFFFF;
            if (code == 32 || code == 33 || code == 1175) throw Blocked(name); // in use, locked, or could not be replaced
            throw;
        }
        finally { if (created && !keep) File.Delete(temp); }
        if (Hash(File.ReadAllBytes(path)) != wanted) throw new IOException(name + " did not verify after writing. Reopen the installer.");
    }

    static IOException Blocked(string name)
    {
        return new IOException("Windows would not change " + name +
            ". It may be in use or read-only, or this folder may not allow changes. Close the game, then try again.");
    }
}
