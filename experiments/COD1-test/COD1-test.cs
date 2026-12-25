// TEST BUILD, not released. Changes two campaign files of Call of Duty (2003): cgamex86.dll (HUD and
// field of view) and uix86.dll (menus). Both are first copied to .bak. CoDSP.exe, multiplayer and
// United Offensive files are never opened for writing. Compile with build.ps1 in this folder.
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Security.Cryptography;

[assembly: System.Reflection.AssemblyTitle("Call of Duty Ultrawide - test")]
[assembly: System.Reflection.AssemblyProduct("COD Ultrawide - Call of Duty (2003, test build)")]
[assembly: System.Reflection.AssemblyDescription("Test build for the Steam version, campaign only. Not yet checked in game.")]
[assembly: System.Reflection.AssemblyVersion("0.1.0.0")]

internal static partial class Game
{
    static readonly string Folder = Path.GetDirectoryName(typeof(Game).Assembly.Location);
    static readonly GameFile[] Files = { new GameFile("cgamex86"), new GameFile("uix86") };

    // Read by the shared menu.
    internal static bool SteamMode { get { return true; } }
    internal static bool OldPatch { get { return false; } }
    internal static bool RestoreOnly { get; private set; }
    // Our change is there, but incomplete, damaged or from another test build.
    internal static bool Outdated { get; private set; }
    internal static string BackupName { get { return "cgamex86.dll.bak, uix86.dll.bak"; } }
    internal static int Preferred() { return Choices.Length - 1; }

    internal static string LaunchOptions(int selection)
    {
        Preset p = Choices[selection];
        return "+set r_mode -1 +set r_customwidth " + p.Width + " +set r_customheight " + p.Height;
    }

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
        readonly int stockSize, tailSize, changes, relocFrom, relocTo, relocSize;
        public State Now;
        public int Preset;
        public byte[] Bytes;

        public GameFile(string name)
        {
            Name = name + ".dll"; Target = Path.Combine(Folder, Name); Backup = Target + ".bak";
            using (Stream s = typeof(Game).Assembly.GetManifestResourceStream(name + ".patch"))
            using (MemoryStream copy = new MemoryStream()) { s.CopyTo(copy); data = copy.ToArray(); }
            stock = BitConverter.ToString(data, 4, 32).Replace("-", "");
            patched = BitConverter.ToString(data, 36, 32).Replace("-", "");
            relocFrom = BitConverter.ToInt32(data, 68); relocTo = BitConverter.ToInt32(data, 72); relocSize = BitConverter.ToInt32(data, 76);
            stockSize = BitConverter.ToInt32(data, 80); tailSize = BitConverter.ToInt32(data, 84); changes = BitConverter.ToInt32(data, 88);
        }

        // The stock file with our changes. The last 4 bytes, which Windows does not load, hold the preset.
        public byte[] Patch(byte[] original, int selection)
        {
            byte[] result = new byte[stockSize + tailSize];
            original.CopyTo(result, 0);
            Array.Copy(data, data.Length - tailSize, result, stockSize, tailSize);
            Array.Copy(original, relocFrom, result, relocTo, relocSize);
            int at = 92;
            for (int i = 0; i < changes; i++)
            {
                int offset = BitConverter.ToInt32(data, at), length = BitConverter.ToInt32(data, at + 4);
                Array.Copy(data, at + 8, result, offset, length);
                at += 8 + length;
            }
            if (Hash(result) != patched) throw new IOException(Name + " did not come out as expected. No changes made.");
            BitConverter.GetBytes(selection + 1).CopyTo(result, result.Length - 4);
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
                int value = BitConverter.ToInt32(Bytes, Bytes.Length - 4) - 1;
                byte[] plain = (byte[])Bytes.Clone();
                Array.Clear(plain, plain.Length - 4, 4);
                if (value >= 0 && value < Choices.Length && Hash(plain) == patched) { Now = State.Ours; Preset = value; return; }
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
        RestoreOnly = Outdated = false;
        int ours = 0, stock = 0, preset = -1; bool same = true; string odd = null;
        foreach (GameFile f in Files)
        {
            f.Inspect();
            if (f.Now == State.Stock) stock++;
            else if (f.Now == State.Ours || f.Now == State.Damaged)
            {
                ours++;
                if (f.Now == State.Damaged) same = false;
                else if (preset >= 0 && preset != f.Preset) same = false;
                else preset = f.Preset;
            }
            else if (odd == null) odd = f.Name;
        }
        if (odd != null && ours == 0)
        {
            foreach (GameFile f in Files)
                if (f.Now == State.Missing) throw new IOException("Place COD1-test-installer.exe in the Call of Duty folder, beside cgamex86.dll and uix86.dll, then reopen it.");
            throw new IOException("Unknown version or modification of " + odd + ". Only the current Steam version is supported. Nothing was changed.");
        }
        if (stock == Files.Length) return -1;
        RestoreOnly = odd != null;
        Outdated = !same || ours != Files.Length;
        return preset < 0 ? Choices.Length - 1 : preset;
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

    internal static void Change(int expected, int selection)
    {
        if (selection < -1 || selection >= Choices.Length) throw new ArgumentOutOfRangeException("selection");
        if (Process.GetProcessesByName("CoDSP").Length != 0) throw new IOException("Close Call of Duty before making changes.");
        if (Detect() != expected) throw new IOException("The game folder changed. Reopen the installer.");
        if (RestoreOnly && selection >= 0) throw new IOException("Only Remove mod is available for this version of the game.");

        // Everything is read, checked and backed up before the first game file changes.
        List<GameFile> todo = new List<GameFile>();
        List<byte[]> wanted = new List<byte[]>(), before = new List<byte[]>();
        foreach (GameFile f in Files)
        {
            bool ours = f.Now == State.Ours || f.Now == State.Damaged;
            if (selection < 0 && !ours) continue;
            f.Save();
            byte[] original = f.Original();
            todo.Add(f); before.Add(f.Bytes); wanted.Add(selection < 0 ? original : f.Patch(original, selection));
        }
        int done = 0;
        try { for (; done < todo.Count; done++) todo[done].Write(wanted[done]); }
        catch (Exception ex)
        {
            // Keep the two files a pair: put the first one back if the second would not change.
            for (int i = done - 1; i >= 0; i--)
                try { todo[i].Write(before[i]); }
                catch (Exception) { throw new IOException(ex.Message + " " + todo[i].Name + " was already changed. Reopen the installer and click Update mod or Remove mod."); }
            throw;
        }
        int now = -1;
        try { now = Detect(); } catch (IOException) { if (selection >= 0) throw; return; } // an unknown file is left alone
        if (now != selection || Outdated) throw new IOException("The change did not verify. Reopen the installer.");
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
