// TEST BUILD, not released. Installs one mod file, hid.dll, beside h1_sp64_ship.exe. The file sets the
// ratio while the campaign runs. The EXE is only read, to check its version. Multiplayer is a separate
// program in the same folder and loads the file too, so the mod must be removed before playing it.
// Profiled, SteamBuild, Original and Size come from mod/profile.rs. build.ps1 writes them to
// Profile.generated.cs. While that profile is empty, nothing can be installed.
// Compile with build.ps1 in this folder.
using System;
using System.Diagnostics;
using System.IO;
using System.Security.Cryptography;
using System.Text;

[assembly: System.Reflection.AssemblyTitle("Modern Warfare Remastered Ultrawide - DLL test")]
[assembly: System.Reflection.AssemblyProduct("COD Ultrawide - Modern Warfare Remastered (2017, DLL test build)")]
[assembly: System.Reflection.AssemblyDescription("Test build, campaign only. Not yet checked in game.")]
[assembly: System.Reflection.AssemblyVersion("0.1.0.0")]

internal static partial class Game
{
    const string GameFile = "h1_sp64_ship.exe", ModName = "hid.dll";
    const string ModTag = "COD-ULTRAWIDE-H1\0\0\0\0";
    const string NotReady = "Not ready: this installer was built without a profile of the game, so it cannot install anything.";
    static readonly string Folder = Path.GetDirectoryName(typeof(Game).Assembly.Location);
    static readonly string Target = Path.Combine(Folder, GameFile);
    static readonly string ModPath = Path.Combine(Folder, ModName);

    // Read by the shared menu. No older patcher exists for this game.
    internal static bool SteamMode { get { return true; } }
    internal static bool OldPatch { get { return false; } }
    internal static bool Ready { get { return Profiled; } }
    internal static bool RestoreOnly { get; private set; }
    // Our mod file is there but is damaged or from another test build.
    internal static bool Outdated { get; private set; }
    internal static bool CheckBackup(int current) { return false; }
    internal static string BackupName { get { return ModName; } }

    static string Hash(byte[] bytes)
    {
        using (SHA256 sha = SHA256.Create())
            return BitConverter.ToString(sha.ComputeHash(bytes)).Replace("-", "");
    }

    // The game's settings are not read. The last entry is "check only" and is preselected in this test build.
    // It stores the game's own 64:27, which tells the mod file to change nothing.
    internal static int Preferred() { return Choices.Length - 1; }
    internal static bool CheckOnly(int selection) { return selection == Choices.Length - 1; }

    // ---- h1_sp64_ship.exe: only read ----

    static bool Supported()
    {
        if (!Profiled) return false; // no file can match an empty profile
        FileInfo info = new FileInfo(Target);
        if (!info.Exists)
        {
            if (InstalledMod() >= 0) return false; // the game is gone, so only offer to remove the mod
            throw new IOException("Place MWR-DLL-test-installer.exe in the same folder as " + GameFile + ", then reopen it.");
        }
        if ((info.Attributes & FileAttributes.ReparsePoint) != 0)
            throw new IOException("Use the actual game files in this folder. File links are unsupported.");
        return info.Length == Size && Hash(File.ReadAllBytes(Target)) == Original;
    }

    // ---- The mod file ----

    static byte[] EmbeddedMod()
    {
        using (Stream source = typeof(Game).Assembly.GetManifestResourceStream("mod.dll"))
        using (MemoryStream copy = new MemoryStream())
        {
            source.CopyTo(copy);
            return copy.ToArray();
        }
    }

    static int RatioPosition(byte[] library)
    {
        int found = Encoding.GetEncoding(28591).GetString(library).IndexOf(ModTag, StringComparison.Ordinal);
        return found < 0 || found > library.Length - ModTag.Length - 4 ? -1 : found + ModTag.Length;
    }

    // Only a file carrying our tag is ever replaced or removed.
    static int InstalledMod()
    {
        bool folder = Directory.Exists(ModPath);
        if (!folder && !File.Exists(ModPath)) return -1;
        byte[] library = folder || new FileInfo(ModPath).Length > 1048576 ? new byte[0] : File.ReadAllBytes(ModPath);
        int position = RatioPosition(library);
        if (position < 0)
            throw new IOException("Another mod is using " + ModName + " in this folder. Move that file, then reopen the installer.");
        // A damaged ratio counts as check only. Detect then reports the file as damaged.
        int index = Array.FindIndex(Choices, p => p.Ratio == BitConverter.ToSingle(library, position));
        return index < 0 ? Preferred() : index;
    }

    static byte[] ModFor(int selection)
    {
        byte[] library = EmbeddedMod();
        BitConverter.GetBytes(Choices[selection].Ratio).CopyTo(library, RatioPosition(library));
        return library;
    }

    static void SetMod(int selection)
    {
        InstalledMod(); // refuse a file that is not ours
        if (selection < 0) Named(ModPath, delegate { File.Delete(ModPath); });
        else Publish(ModFor(selection), ModPath);
    }

    // Windows' own messages for these two cases do not say which file is meant.
    static void Named(string path, Action action)
    {
        try { action(); }
        catch (UnauthorizedAccessException) { throw Blocked(path); }
        catch (IOException ex)
        {
            int code = System.Runtime.InteropServices.Marshal.GetHRForException(ex) & 0xFFFF;
            if (code == 32 || code == 33) throw Blocked(path); // in use, or locked
            throw;
        }
    }

    static IOException Blocked(string path)
    {
        return new IOException("Windows would not change " + Path.GetFileName(path) +
            ". It may be in use or read-only, or this folder may not allow changes. Close the game, then try again.");
    }

    // ---- Menu actions ----

    // Campaign or multiplayer from this folder. While a program starts or closes, Windows cannot say where
    // it runs from. Skip it once it has ended, else ask again for up to a second, then assume this folder.
    static bool Running(string name)
    {
        foreach (Process process in Process.GetProcessesByName(name))
            using (process)
                for (int attempt = 1; ; attempt++)
                {
                    string path = PathOf(process);
                    if (path != null)
                    {
                        if (string.Equals(Path.GetDirectoryName(path), Folder, StringComparison.OrdinalIgnoreCase)) return true;
                        break;
                    }
                    if (Ended(process)) break;
                    if (attempt == 10) return true;
                    System.Threading.Thread.Sleep(100);
                    process.Refresh();
                }
        return false;
    }

    static string PathOf(Process process)
    {
        try { return process.MainModule.FileName; }
        catch (NullReferenceException) { return null; } // .NET can return a missing or empty module at that moment
        catch (InvalidOperationException) { return null; }
        catch (System.ComponentModel.Win32Exception) { return null; }
    }

    static bool Ended(Process process)
    {
        try { return process.HasExited; }
        catch (InvalidOperationException) { return true; }
        catch (System.ComponentModel.Win32Exception) { return false; }
    }

    internal static int Detect()
    {
        RestoreOnly = Outdated = false;
        int installed = InstalledMod();
        if (!Supported())
        {
            if (installed < 0 && !Profiled) throw new IOException(NotReady);
            if (installed < 0)
                throw new IOException("Unknown version or modification of " + GameFile + ". Only Steam build " + SteamBuild + " is supported.");
            RestoreOnly = true;
            return installed;
        }
        Outdated = installed >= 0 && Hash(File.ReadAllBytes(ModPath)) != Hash(ModFor(installed));
        return installed;
    }

    internal static void Change(int expected, int selection)
    {
        if (selection < -1 || selection >= Choices.Length) throw new ArgumentOutOfRangeException("selection");
        if (Running("h1_sp64_ship") || Running("h1_mp64_ship"))
            throw new IOException("Close Modern Warfare Remastered before making changes.");
        if (!Profiled && selection >= 0) throw new IOException(NotReady);
        if (Detect() != expected)
            throw new IOException("The game folder changed. Reopen the installer.");
        if (RestoreOnly && selection >= 0)
            throw new IOException("Only Remove mod is available for this version of the game.");
        SetMod(selection);
        if (InstalledMod() != selection || (!RestoreOnly && (Detect() != selection || Outdated)))
            throw new IOException("The change did not verify. Reopen the installer.");
    }

    // Writes a complete, verified file beside the target, then swaps it in.
    static void Publish(byte[] bytes, string path)
    {
        string wanted = Hash(bytes), temp = path + "." + Guid.NewGuid().ToString("N") + ".tmp";
        bool created = false, keep = false;
        try
        {
            Named(path, delegate
            {
                using (FileStream stream = new FileStream(temp, FileMode.CreateNew, FileAccess.Write, FileShare.None))
                {
                    created = true;
                    stream.Write(bytes, 0, bytes.Length);
                    stream.Flush(true);
                }
                if (Hash(File.ReadAllBytes(temp)) != wanted)
                    throw new IOException("Temporary file did not pass verification. No changes made.");
                if (File.Exists(path))
                {
                    try { File.Replace(temp, path, null); }
                    catch (IOException)
                    {
                        // Windows can fail after taking the old file away. Finish the swap in that case.
                        if (File.Exists(path)) throw;
                        keep = true; // the only complete copy now
                        try { File.Move(temp, path); }
                        catch (Exception)
                        {
                            throw new IOException("Windows stopped halfway. Rename " + Path.GetFileName(temp) + " in this folder to " + Path.GetFileName(path) + ".");
                        }
                    }
                }
                else File.Move(temp, path);
                created = false;
            });
        }
        finally { if (created && !keep) File.Delete(temp); }
        if (Hash(File.ReadAllBytes(path)) != wanted)
            throw new IOException(Path.GetFileName(path) + " did not verify after writing. Reopen the installer.");
    }
}
