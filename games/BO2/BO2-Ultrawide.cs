using System;
using System.Diagnostics;
using System.IO;
using System.Security.Cryptography;
using System.Text;

[assembly: System.Reflection.AssemblyTitle("Black Ops II Ultrawide - DLL test")]
[assembly: System.Reflection.AssemblyProduct("COD Ultrawide - Black Ops II (2012, DLL test build)")]
[assembly: System.Reflection.AssemblyDescription("Test build for Steam build 26246181, campaign only. Not yet checked in game.")]
[assembly: System.Reflection.AssemblyVersion("0.1.0.0")]

internal static partial class Game
{
    const string GameFile = "t6sp.exe", ModName = "faultrep.dll", SteamBuild = "26246181";
    const string ModTag = "COD-ULTRAWIDE-BO2\0\0\0";
    const string Original = "6ECB35C2EBA856A63F70F2DB110A42F0BCCAF3B87A7A5FFF6AC39628321B9858";
    const int Size = 11127288, RatioOffset = 0x724C60;
    static readonly string Folder = Path.GetDirectoryName(typeof(Game).Assembly.Location);
    static readonly string Target = Path.Combine(Folder, GameFile);
    static readonly string ModPath = Path.Combine(Folder, ModName);

    internal static bool SteamMode { get { return true; } }
    internal static bool OldPatch { get; private set; }
    internal static bool RestoreOnly { get; private set; }
    internal static bool Outdated { get; private set; }
    internal static bool ExeRestored { get; private set; }
    internal static bool CheckBackup(int current) { return false; }
    internal static string BackupName { get { return ModName; } }

    static string Hash(byte[] bytes)
    {
        using (SHA256 sha = SHA256.Create())
            return BitConverter.ToString(sha.ComputeHash(bytes)).Replace("-", "");
    }

    internal static int Preferred() { return Choices.Length - 1; }

    static byte[] OriginalBytes(out int patched)
    {
        patched = -1;
        FileInfo info = new FileInfo(Target);
        if (!info.Exists)
        {
            if (InstalledMod() >= 0) return null;
            throw new IOException("Place BO2-DLL-test-installer.exe in the same folder as " + GameFile + ", then reopen it.");
        }
        if ((info.Attributes & FileAttributes.ReparsePoint) != 0)
            throw new IOException("Use the actual game files in this folder. File links are unsupported.");
        if (info.Length != Size) return null;
        byte[] bytes = File.ReadAllBytes(Target);
        if (bytes.Length != Size) return null;
        if (Hash(bytes) == Original) return bytes;
        float ratio = BitConverter.ToSingle(bytes, RatioOffset);
        BitConverter.GetBytes(16f / 9f).CopyTo(bytes, RatioOffset);
        int index = Array.FindIndex(Choices, p => p.Ratio == ratio);
        if (index < 0 || Hash(bytes) != Original) return null;
        patched = index;
        return bytes;
    }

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

    static int InstalledMod()
    {
        bool folder = Directory.Exists(ModPath);
        if (!folder && !File.Exists(ModPath)) return -1;
        byte[] library = folder || new FileInfo(ModPath).Length > 1048576 ? new byte[0] : File.ReadAllBytes(ModPath);
        int position = RatioPosition(library);
        if (position < 0)
            throw new IOException("Another mod is using " + ModName + " in this folder. Move that file, then reopen the installer.");
        int index = Array.FindIndex(Choices, p => p.Ratio == BitConverter.ToSingle(library, position));
        return index < 0 ? Choices.Length - 1 : index;
    }

    static byte[] ModFor(int selection)
    {
        byte[] library = EmbeddedMod();
        BitConverter.GetBytes(Choices[selection].Ratio).CopyTo(library, RatioPosition(library));
        return library;
    }

    static void SetMod(int selection)
    {
        InstalledMod();
        if (selection < 0) Named(ModPath, delegate { File.Delete(ModPath); });
        else Publish(ModFor(selection), ModPath);
    }

    static void Named(string path, Action action)
    {
        try { action(); }
        catch (UnauthorizedAccessException) { throw Blocked(path); }
        catch (IOException ex)
        {
            int code = System.Runtime.InteropServices.Marshal.GetHRForException(ex) & 0xFFFF;
            if (code == 32 || code == 33) throw Blocked(path);
            throw;
        }
    }

    static IOException Blocked(string path)
    {
        return new IOException("Windows would not change " + Path.GetFileName(path) +
            ". It may be in use or read-only, or this folder may not allow changes. Close the game, then try again.");
    }

    internal static int Detect()
    {
        OldPatch = RestoreOnly = Outdated = false;
        int installed = InstalledMod(), patched;
        if (OriginalBytes(out patched) == null)
        {
            if (installed < 0)
                throw new IOException("Unknown version or modification of " + GameFile + ". Only Steam build " + SteamBuild + " is supported.");
            RestoreOnly = true;
            return installed;
        }
        OldPatch = patched >= 0;
        Outdated = !OldPatch && installed >= 0 && Hash(File.ReadAllBytes(ModPath)) != Hash(ModFor(installed));
        return OldPatch ? patched : installed;
    }

    internal static void Change(int expected, int selection)
    {
        if (selection < -1 || selection >= Choices.Length) throw new ArgumentOutOfRangeException("selection");
        foreach (string name in new[] { "t6sp", "t6mp", "t6zm" })
            if (Process.GetProcessesByName(name).Length != 0) throw new IOException("Close Black Ops II before making changes.");
        ExeRestored = false;
        bool wasOldPatch = OldPatch;
        if (Detect() != expected || OldPatch != wasOldPatch)
            throw new IOException("The game folder changed. Reopen the installer.");
        if (RestoreOnly && selection >= 0)
            throw new IOException("Only Remove mod is available for this version of the game.");
        if (OldPatch)
        {
            int patched;
            byte[] original = OriginalBytes(out patched);
            if (original == null) throw new IOException("The game file changed. Reopen the installer.");
            Publish(original, Target);
            ExeRestored = true;
        }
        SetMod(selection);
        if (InstalledMod() != selection || (!RestoreOnly && (Detect() != selection || OldPatch || Outdated)))
            throw new IOException("The change did not verify. Reopen the installer.");
    }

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
                        if (File.Exists(path)) throw;
                        keep = true;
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
