// TEST BUILD, not released. Installs one mod file, XINPUT1_3.dll, beside BlackOps.exe. The file
// sets the ratio and a HUD edge margin while the game runs, so BlackOps.exe stays original.
// If BlackOps.exe carries one of our own earlier edits, Install puts the original back first.
// The confirmed patcher in games/BO1 is separate. Compile with build.ps1 in this folder.
using System;
using System.Diagnostics;
using System.IO;
using System.Security.Cryptography;
using System.Text;
using System.Text.RegularExpressions;

[assembly: System.Reflection.AssemblyTitle("Black Ops Ultrawide - DLL test")]
[assembly: System.Reflection.AssemblyProduct("COD Ultrawide - Black Ops (2010, DLL test build)")]
[assembly: System.Reflection.AssemblyDescription("Test build for Steam build 87954, single-player only. Not yet checked in game.")]
[assembly: System.Reflection.AssemblyVersion("0.1.0.0")]

internal static partial class Game
{
    const string GameFile = "BlackOps.exe", ModName = "XINPUT1_3.dll", SteamBuild = "87954";
    const string ModTag = "COD-ULTRAWIDE-BO1\0\0\0";
    const string Original = "5F7E83FA34090B0162C70EF8689452EAEE7F2225E83DF62703E9202EE3209549";
    const int Size = 8101944, RatioOffset = 0x7603CC;
    static readonly string Folder = Path.GetDirectoryName(typeof(Game).Assembly.Location);
    static readonly string Target = Path.Combine(Folder, GameFile);
    static readonly string ModPath = Path.Combine(Folder, ModName);

    // Places changed by the regular patch and by the retired HUD test patch, with the original bytes.
    static readonly int[] EditedAt = { 0xB7CDA, 0xB7D57 };
    static readonly byte[][] EditedStock = {
        Hex("D9E80F28C2F30F5EC18D4620F30F1144240C50F30F59C48D4E18F30F11442408F30F5ED35183EC20D954241C0F28C2D95C2418"),
        Hex("D9E883C4288D5630528D46285083EC20D954241C8D4668D95C2418") };

    // Read by the shared menu. OldPatch means BlackOps.exe itself still has one of our edits.
    internal static bool SteamMode { get { return true; } }
    internal static bool OldPatch { get; private set; }
    internal static bool RestoreOnly { get; private set; }
    // Our mod file is there but is damaged or from another test build.
    internal static bool Outdated { get; private set; }
    internal static bool CheckBackup(int current) { return false; }
    internal static string BackupName { get { return ModName; } }

    static byte[] Hex(string text)
    {
        byte[] bytes = new byte[text.Length / 2];
        for (int i = 0; i < bytes.Length; i++) bytes[i] = Convert.ToByte(text.Substring(i * 2, 2), 16);
        return bytes;
    }

    static string Hash(byte[] bytes)
    {
        using (SHA256 sha = SHA256.Create())
            return BitConverter.ToString(sha.ComputeHash(bytes)).Replace("-", "");
    }

    // Preselects the resolution the game is set to.
    internal static int Preferred()
    {
        try
        {
            string cfg = Path.Combine(Folder, "players", "config.cfg");
            if (File.Exists(cfg) && new FileInfo(cfg).Length < 1048576)
            {
                Match m = Regex.Match(File.ReadAllText(cfg), @"(?im)^\s*seta\s+r_mode\s+""(\d{3,5})x(\d{3,5})""");
                if (m.Success)
                {
                    float value = (float)int.Parse(m.Groups[1].Value) / int.Parse(m.Groups[2].Value);
                    int i = Array.FindIndex(Choices, p => p.Ratio == value);
                    if (i >= 0) return i;
                }
            }
        }
        catch (IOException) { }
        catch (UnauthorizedAccessException) { }
        return Choices.Length - 1;
    }

    // ---- BlackOps.exe: read, and at most put back to the original ----

    // Returns the original bytes when the file is original or has only our own edits. Otherwise null.
    static byte[] OriginalBytes(out int patched)
    {
        patched = -1;
        FileInfo info = new FileInfo(Target);
        if (!info.Exists)
            throw new IOException("Place BO1-DLL-test-installer.exe in the same folder as " + GameFile + ", then reopen it.");
        if ((info.Attributes & FileAttributes.ReparsePoint) != 0)
            throw new IOException("Use the actual game files in this folder. File links are unsupported.");
        if (info.Length != Size) return null;
        byte[] bytes = File.ReadAllBytes(Target);
        if (bytes.Length != Size) return null;
        if (Hash(bytes) == Original) return bytes;
        float ratio = BitConverter.ToSingle(bytes, RatioOffset);
        BitConverter.GetBytes(16f / 9f).CopyTo(bytes, RatioOffset);
        for (int i = 0; i < EditedAt.Length; i++) EditedStock[i].CopyTo(bytes, EditedAt[i]);
        int index = Array.FindIndex(Choices, p => p.Ratio == ratio);
        if (index < 0 || Hash(bytes) != Original) return null;
        patched = index;
        return bytes;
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
        int index = position < 0 ? -1 : Array.FindIndex(Choices, p => p.Ratio == BitConverter.ToSingle(library, position));
        if (index < 0)
            throw new IOException("Another mod is using " + ModName + " in this folder. Move that file, then reopen the installer.");
        return index;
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
            ". It may be read-only or in use. Close the game and other programs, then try again.");
    }

    // ---- Menu actions ----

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
        if (Process.GetProcessesByName("BlackOps").Length + Process.GetProcessesByName("BlackOpsMP").Length != 0)
            throw new IOException("Close Black Ops before making changes.");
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
            Publish(original, Target); // the .bak file is left as it is
        }
        SetMod(selection);
        if (InstalledMod() != selection || (!RestoreOnly && (Detect() != selection || OldPatch || Outdated)))
            throw new IOException("The change did not verify. Reopen the installer.");
    }

    // Writes a complete, verified file beside the target, then swaps it in.
    static void Publish(byte[] bytes, string path)
    {
        string wanted = Hash(bytes), temp = path + "." + Guid.NewGuid().ToString("N") + ".tmp";
        bool created = false;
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
                        File.Move(temp, path);
                    }
                }
                else File.Move(temp, path);
                created = false;
            });
        }
        finally { if (created) File.Delete(temp); }
        if (Hash(File.ReadAllBytes(path)) != wanted)
            throw new IOException(Path.GetFileName(path) + " did not verify after writing. Reopen the installer.");
    }
}
