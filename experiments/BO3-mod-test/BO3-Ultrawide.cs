// Installs the Black Ops III campaign mod as a folder in the game's mods folder, the place the game
// itself loads mods from. Never opens BlackOps3.exe, saves or other mods.
// Compile with build-installer.ps1 in this folder.
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Linq;
using System.Security.Cryptography;
using System.Text;
using System.Text.RegularExpressions;

[assembly: System.Reflection.AssemblyTitle("Black Ops III Ultrawide")]
[assembly: System.Reflection.AssemblyProduct("COD Ultrawide - Black Ops III (2015)")]
[assembly: System.Reflection.AssemblyDescription("Test build. Adds a mod folder made with the official Mod Tools. Campaign only.")]
[assembly: System.Reflection.AssemblyVersion("0.3.0.0")]

internal static partial class Game
{
    internal const string ModName = "cod_ultrawide_test";
    const string GameFile = "BlackOps3.exe", Info = "workshop.json";
    // Names used by an earlier build and no longer shipped. Add to this list, so updating removes them.
    static readonly string[] Retired = { };
    static readonly string Folder = Path.GetDirectoryName(typeof(Game).Assembly.Location);
    static readonly string Mods = Path.Combine(Folder, "mods");
    static readonly string ModFolder = Path.Combine(Mods, ModName);
    static readonly string Zone = Path.Combine(ModFolder, "zone");

    // Read by the shared menu. No older patcher exists for this game.
    internal static bool SteamMode { get { return true; } }
    internal static bool OldPatch { get { return false; } }
    internal static bool RestoreOnly { get; private set; }
    // The mod is there but is damaged, incomplete or from another build.
    internal static bool Outdated { get; private set; }
    internal static bool CheckBackup(int current) { return false; }
    internal static string BackupName { get { return ModName; } }
    internal static int Preferred() { return 0; }

    static string Hash(byte[] bytes)
    {
        using (SHA256 sha = SHA256.Create())
            return BitConverter.ToString(sha.ComputeHash(bytes)).Replace("-", "");
    }

    // The mod's files are stored in this program as "zone/<name>". The info file comes first:
    // it marks the folder as ours, so an interrupted install can still be recognized.
    static readonly string[] Shipped = typeof(Game).Assembly.GetManifestResourceNames()
        .Where(n => n.StartsWith("zone/", StringComparison.Ordinal)).Select(n => n.Substring(5))
        .OrderBy(n => n == Info ? 0 : 1).ThenBy(n => n, StringComparer.Ordinal).ToArray();

    static byte[] Embedded(string name)
    {
        using (Stream source = typeof(Game).Assembly.GetManifestResourceStream("zone/" + name))
        using (MemoryStream copy = new MemoryStream())
        {
            source.CopyTo(copy);
            return copy.ToArray();
        }
    }

    static string InZone(string name) { return Path.Combine(Zone, name); }

    static IEnumerable<string> Present()
    {
        return Shipped.Concat(Retired).Where(n => File.Exists(InZone(n)));
    }

    static bool IsLink(string path)
    {
        return Directory.Exists(path) && (File.GetAttributes(path) & FileAttributes.ReparsePoint) != 0;
    }

    // Stops at anything in our folder's place that this installer or our build script did not make.
    static bool Installed()
    {
        if (File.Exists(ModFolder) || File.Exists(Zone) || IsLink(ModFolder) || IsLink(Zone) || Shipped.Any(n => Directory.Exists(InZone(n))))
            throw new IOException("Something else is using mods\\" + ModName + ". Move it, then reopen the installer.");
        string info = InZone(Info);
        if (File.Exists(info))
        {
            string text = new FileInfo(info).Length > 65536 ? "" : File.ReadAllText(info);
            if (!Regex.IsMatch(text, "\"FolderName\"\\s*:\\s*\"" + ModName + "\""))
                throw new IOException("Another mod is using mods\\" + ModName + ". Move that folder, then reopen the installer.");
        }
        return Present().Any();
    }

    // ---- Menu actions. Selection 0 is the mod, -1 is no mod. ----

    internal static int Detect()
    {
        RestoreOnly = Outdated = false;
        bool installed = Installed();
        if (!File.Exists(Path.Combine(Folder, GameFile)))
        {
            if (!installed)
                throw new IOException("Place BO3-Ultrawide-patcher.exe in the same folder as " + GameFile + ", then reopen it.");
            RestoreOnly = true;
            return 0;
        }
        if (!installed) return -1;
        Outdated = Retired.Any(n => File.Exists(InZone(n)))
            || Shipped.Any(n => !File.Exists(InZone(n)) || Hash(File.ReadAllBytes(InZone(n))) != Hash(Embedded(n)));
        return 0;
    }

    internal static void Change(int expected, int selection)
    {
        if (selection < -1 || selection >= Choices.Length) throw new ArgumentOutOfRangeException("selection");
        if (Process.GetProcessesByName("BlackOps3").Length != 0) throw new IOException("Close Black Ops III before making changes.");
        if (Detect() != expected)
            throw new IOException("The game folder changed. Reopen the installer.");
        if (RestoreOnly && selection >= 0)
            throw new IOException("Only Remove mod is available without " + GameFile + ".");
        if (selection < 0) Remove(); else Install();
        if (Installed() != (selection >= 0) || (!RestoreOnly && (Detect() != selection || Outdated)))
            throw new IOException("The change did not verify. Reopen the installer.");
    }

    static void Install()
    {
        try { Directory.CreateDirectory(Zone); }
        catch (UnauthorizedAccessException) { throw Blocked(Zone); }
        foreach (string name in Shipped)
        {
            byte[] bytes = Embedded(name);
            string path = InZone(name);
            if (!File.Exists(path) || Hash(File.ReadAllBytes(path)) != Hash(bytes)) Publish(bytes, path);
        }
        foreach (string name in Retired) Delete(name);
    }

    // Deletes only files this mod ships, then folders that are empty. The info file goes last.
    static void Remove()
    {
        foreach (string name in Retired.Concat(Shipped.Reverse())) Delete(name);
        foreach (string folder in new[] { Zone, ModFolder, Mods })
        {
            if (!Directory.Exists(folder)) continue;
            if (IsLink(folder) || Directory.EnumerateFileSystemEntries(folder).Any()) break;
            // The mod is already gone, so a folder that Windows holds on to does not matter.
            try { Directory.Delete(folder); } catch (IOException) { break; } catch (UnauthorizedAccessException) { break; }
        }
    }

    static void Delete(string name)
    {
        string path = InZone(name);
        if (File.Exists(path)) Named(path, delegate { File.Delete(path); });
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
            ". It may be in use or read-only, or this folder may not allow changes. Close the game and the Mod Tools, then try again.");
    }

    // Writes a complete, verified file beside the target, then swaps it in.
    static void Publish(byte[] bytes, string path)
    {
        string wanted = Hash(bytes), temp = path + "." + Guid.NewGuid().ToString("N") + ".tmp";
        try
        {
            Named(path, delegate
            {
                using (FileStream stream = new FileStream(temp, FileMode.CreateNew, FileAccess.Write, FileShare.None))
                {
                    stream.Write(bytes, 0, bytes.Length);
                    stream.Flush(true);
                }
                if (Hash(File.ReadAllBytes(temp)) != wanted)
                    throw new IOException("Temporary file did not pass verification. " + Path.GetFileName(path) + " was not changed.");
                if (File.Exists(path)) File.Delete(path);
                File.Move(temp, path);
            });
        }
        finally { if (File.Exists(temp)) File.Delete(temp); }
        if (Hash(File.ReadAllBytes(path)) != wanted)
            throw new IOException(Path.GetFileName(path) + " did not verify after writing. Reopen the installer.");
    }
}
