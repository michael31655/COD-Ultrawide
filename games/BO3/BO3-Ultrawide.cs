using System;
using System.Diagnostics;
using System.IO;
using System.Security.Cryptography;
using System.Text;
using System.Text.RegularExpressions;

[assembly: System.Reflection.AssemblyTitle("Black Ops III Ultrawide")]
[assembly: System.Reflection.AssemblyProduct("COD Ultrawide - Black Ops III (2015)")]
[assembly: System.Reflection.AssemblyDescription("Campaign only. Remove the mod before playing multiplayer or Zombies.")]
[assembly: System.Reflection.AssemblyVersion("1.4.0.0")]

internal static partial class Game
{
    const string GameFile = "BlackOps3.exe", ModName = "d3d11.dll", ModTag = "COD-ULTRAWIDE-B3-LAYER";
    static readonly string Folder = Path.GetDirectoryName(typeof(Game).Assembly.Location);
    static readonly string ModPath = Path.Combine(Folder, ModName);

    internal static bool SteamMode { get { return true; } }
    internal static bool OldPatch { get { return false; } }
    internal static bool RestoreOnly { get; private set; }
    internal static bool Outdated { get; private set; }
    internal static bool CheckBackup(int current) { return false; }
    internal static string BackupName { get { return ModName; } }
    internal static int Preferred() { return 0; }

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

    static int InstalledMod()
    {
        bool folder = Directory.Exists(ModPath);
        if (!folder && !File.Exists(ModPath)) return -1;
        byte[] library = folder || new FileInfo(ModPath).Length > 4194304 ? new byte[0] : File.ReadAllBytes(ModPath);
        if (Encoding.GetEncoding(28591).GetString(library).IndexOf(ModTag, StringComparison.Ordinal) < 0)
            throw new IOException("Another mod is using " + ModName + " in this folder. Move that file, then reopen the installer. ReShade works next to this mod if its file is named dxgi.dll.");
        return 0;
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

    const string Wanted = "120";
    static readonly string Settings = Path.Combine(Folder, "players", "config.ini");
    static readonly string OldView = Path.Combine(Folder, "COD-Ultrawide-BO3-FOV.txt");
    static readonly Encoding Bytes = Encoding.GetEncoding(28591);
    static readonly Regex ViewLine = new Regex("^([ \\t]*FOV[ \\t]*=[ \\t]*\")([0-9]{1,3}(?:\\.[0-9]+)?)(?=\")", RegexOptions.Multiline);

    internal static string View { get; private set; }
    internal static string Note { get; private set; }
    internal static bool FirstStart { get { return !File.Exists(Settings); } }
    internal static bool ViewLow { get { return View != null && !IsWanted(View); } }

    static bool IsWanted(string value)
    {
        return decimal.Parse(value, System.Globalization.CultureInfo.InvariantCulture) == 120;
    }

    static string ReadView(string path)
    {
        try
        {
            if (!File.Exists(path) || new FileInfo(path).Length > 1048576) return null;
            MatchCollection found = ViewLine.Matches(Bytes.GetString(File.ReadAllBytes(path)));
            return found.Count == 1 ? found[0].Groups[2].Value : null;
        }
        catch (IOException) { return null; }
        catch (UnauthorizedAccessException) { return null; }
    }

    static bool WriteView(string value)
    {
        try
        {
            string text = Bytes.GetString(File.ReadAllBytes(Settings));
            Publish(Bytes.GetBytes(ViewLine.Replace(text, delegate(Match m) { return m.Groups[1].Value + value; })), Settings);
        }
        catch (IOException) { }
        catch (UnauthorizedAccessException) { }
        return ReadView(Settings) == value;
    }

    static void RaiseView(bool wasInstalled)
    {
        const string start = " Start the game from Steam. Remove the mod before playing multiplayer or Zombies.";
        string now = ReadView(Settings);
        if (now == null)
            Note = FirstStart
                ? "Mod installed. Field of View is not set yet. Start the game once, close it and reopen this installer, or set it to 120 in the game."
                : "Mod installed, but Field of View could not be read. Set it to 120 in the game.";
        else if (IsWanted(now)) Note = "Mod installed. Field of View is already 120." + start;
        else
        {
            bool saved = true;
            if (!wasInstalled || ReadView(OldView) == null)
            {
                try { Publish(Bytes.GetBytes("Field of View before the mod. Remove mod puts it back.\r\nFOV = \"" + now + "\"\r\n"), OldView); }
                catch (IOException) { saved = false; }
                catch (UnauthorizedAccessException) { saved = false; }
            }
            Note = saved && WriteView(Wanted)
                ? "Mod installed. Field of View was " + now + " and is now 120." + start
                : "Mod installed, but Field of View could not be changed. Set it to 120 in the game. It is " + now + " now.";
        }
    }

    static void RestoreView()
    {
        const string logs = " You can delete any other COD-Ultrawide-BO3 files too.";
        string now = ReadView(Settings), old = ReadView(OldView);
        bool done = true;
        if (old == null)
            Note = now != null && IsWanted(now)
                ? "Mod removed. Field of View is still 120. Change it in the game if you used another value." + logs
                : "Mod removed. The game is back to how it was." + logs;
        else if (now != null && !IsWanted(now)) Note = "Mod removed. Field of View stays at " + now + ", as you set it." + logs;
        else if (now != null && WriteView(old)) Note = "Mod removed. Field of View is back to " + old + "." + logs;
        else
        {
            done = false;
            Note = "Mod removed, but Field of View could not be put back. It was " + old + ", so set that in the game.";
        }
        if (!done) return;
        try { File.Delete(OldView); }
        catch (IOException) { }
        catch (UnauthorizedAccessException) { }
    }

    internal static int Detect()
    {
        RestoreOnly = Outdated = false;
        View = ReadView(Settings);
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
        if (selection < 0) RestoreView(); else RaiseView(expected >= 0);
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
