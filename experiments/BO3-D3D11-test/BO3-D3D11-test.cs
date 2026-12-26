// Installs one mod file, d3d11.dll, beside BlackOps3.exe. The file changes the picture
// on its way to the screen. BlackOps3.exe is never opened. Campaign, multiplayer and Zombies share that EXE,
// so the mod must be removed before playing online. Compile with build-installer.ps1 in this folder.
using System;
using System.Diagnostics;
using System.IO;
using System.Security.Cryptography;
using System.Text;

[assembly: System.Reflection.AssemblyTitle("Black Ops III Ultrawide")]
[assembly: System.Reflection.AssemblyProduct("COD Ultrawide - Black Ops III (2015)")]
[assembly: System.Reflection.AssemblyDescription("Campaign only. Remove the mod before playing multiplayer or Zombies.")]
[assembly: System.Reflection.AssemblyVersion("1.0.0.0")]

internal static partial class Game
{
    const string GameFile = "BlackOps3.exe", ModName = "d3d11.dll", ModTag = "COD-ULTRAWIDE-B3-LAYER";
    static readonly string Folder = Path.GetDirectoryName(typeof(Game).Assembly.Location);
    static readonly string ModPath = Path.Combine(Folder, ModName);

    // Read by the shared menu. No older patcher exists for this game.
    internal static bool SteamMode { get { return true; } }
    internal static bool OldPatch { get { return false; } }
    internal static bool RestoreOnly { get; private set; }
    internal static bool Outdated { get; private set; }
    internal static bool CheckBackup(int current) { return false; }
    internal static string BackupName { get { return ModName; } }
    internal static int Preferred() { return 0; } // there is one entry in the list

    static string Hash(byte[] bytes)
    {
        using (SHA256 sha = SHA256.Create())
            return BitConverter.ToString(sha.ComputeHash(bytes)).Replace("-", "");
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

    // Only a file carrying our tag is ever replaced or removed.
    static int InstalledMod()
    {
        bool folder = Directory.Exists(ModPath);
        if (!folder && !File.Exists(ModPath)) return -1;
        byte[] library = folder || new FileInfo(ModPath).Length > 4194304 ? new byte[0] : File.ReadAllBytes(ModPath);
        if (Encoding.GetEncoding(28591).GetString(library).IndexOf(ModTag, StringComparison.Ordinal) < 0)
            throw new IOException("Another mod is using " + ModName + " in this folder. Move that file, then reopen the installer. ReShade works next to this mod if its file is named dxgi.dll.");
        return 0;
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

    internal static int Detect()
    {
        RestoreOnly = Outdated = false;
        int installed = InstalledMod();
        if (!File.Exists(Path.Combine(Folder, GameFile)))
        {
            if (installed < 0)
                throw new IOException("Place BO3-Ultrawide-patcher.exe in the same folder as " + GameFile + ", then reopen it.");
            RestoreOnly = true;
            return installed;
        }
        Outdated = installed >= 0 && Hash(File.ReadAllBytes(ModPath)) != Hash(EmbeddedMod());
        return installed;
    }

    internal static void Change(int expected, int selection)
    {
        if (selection < -1 || selection >= Choices.Length) throw new ArgumentOutOfRangeException("selection");
        if (Process.GetProcessesByName("BlackOps3").Length != 0) throw new IOException("Close Black Ops III before making changes.");
        if (Detect() != expected)
            throw new IOException("The game folder changed. Reopen the installer.");
        if (RestoreOnly && selection >= 0)
            throw new IOException("Only Remove mod is available while " + GameFile + " is missing.");
        if (selection < 0) Named(ModPath, delegate { File.Delete(ModPath); });
        else Publish(EmbeddedMod(), ModPath);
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
