using System;
using System.Diagnostics;
using System.IO;
using System.Security.Cryptography;

[assembly: System.Reflection.AssemblyTitle("Advanced Warfare Ultrawide")]
[assembly: System.Reflection.AssemblyProduct("COD Ultrawide - Advanced Warfare (2014)")]
[assembly: System.Reflection.AssemblyDescription("Campaign mod installer. Steam build 24781812. s1_sp64_ship.exe stays original.")]
[assembly: System.Reflection.AssemblyVersion("1.0.0.0")]

// The campaign EXE is encrypted on disk, so it is only read here, to check the version.
// Everything this tool changes is one mod file. See shared/RatioFile.cs.
internal static partial class Game
{
    const string GameFile = "s1_sp64_ship.exe", SteamBuild = "24781812";
    const int Size = 13877232;
    const string Original = "A30A1100F040FF2A248657784ED9CA7173C446614AB4AE5EA24B31BC4CC1FF56";
    static readonly string Folder = Path.GetDirectoryName(typeof(Game).Assembly.Location);
    static readonly string Target = Path.Combine(Folder, GameFile);

    // The EXE is not the supported one but our mod file is present. Only removal is offered.
    internal static bool RestoreOnly { get; private set; }

    internal static int Preferred() { return Choices.Length - 1; }

    static string Hash(byte[] bytes)
    {
        using (SHA256 sha = SHA256.Create())
            return BitConverter.ToString(sha.ComputeHash(bytes)).Replace("-", "");
    }

    static byte[] Read(string file) { return File.ReadAllBytes(file); }

    static string ExeProblem()
    {
        FileInfo info = new FileInfo(Target);
        if (!info.Exists)
            return "Place AW-Ultrawide-patcher.exe in the same folder as " + GameFile + ", then reopen it.";
        if ((info.Attributes & FileAttributes.ReparsePoint) != 0)
            return "Use the actual game files in this folder. File links are unsupported.";
        if (info.Length != Size || Hash(File.ReadAllBytes(Target)) != Original)
            return "Unknown version of " + GameFile + ". Only Steam build " + SteamBuild + " is supported.";
        return null;
    }

    internal static int Detect()
    {
        SteamMode = true; // the menu wording for a mod file, not an EXE edit
        RestoreOnly = false;
        int installed = RatioPreset(); // refuses a hid.dll that is not ours
        string problem = ExeProblem();
        if (problem != null && installed < 0) throw new IOException(problem);
        RestoreOnly = problem != null;
        return installed;
    }

    // There is nothing to back up, because no existing file is changed.
    internal static bool CheckBackup(int current) { return false; }
    internal static string BackupName { get { return RatioName; } }

    internal static void Change(int expected, int selection)
    {
        if (selection < -1 || selection >= Choices.Length) throw new ArgumentOutOfRangeException("selection");
        if (Process.GetProcessesByName("s1_sp64_ship").Length + Process.GetProcessesByName("s1_mp64_ship").Length != 0)
            throw new IOException("Close Advanced Warfare before making changes.");
        if (Detect() != expected)
            throw new IOException("The mod file changed. Reopen the patcher.");
        if (RestoreOnly && selection >= 0)
            throw new IOException("Only Remove mod is available for this version of the game.");
        if (selection == expected) return;
        SetRatioFile(selection);
        // Detect also rejects an unknown EXE, which must not make a finished removal look like a failure.
        if ((selection < 0 ? RatioPreset() : Detect()) != selection)
            throw new IOException("The mod file did not verify. Click Remove mod and try again.");
    }

    // Publish only a complete, verified file.
    static void Stage(byte[] bytes, string wanted, Action<string> commit)
    {
        string temp = RatioPath + "." + Guid.NewGuid().ToString("N") + ".tmp";
        bool created = false;
        try
        {
            using (FileStream stream = new FileStream(temp, FileMode.CreateNew, FileAccess.Write, FileShare.None))
            {
                created = true;
                stream.Write(bytes, 0, bytes.Length);
                stream.Flush(true);
            }
            if (Hash(Read(temp)) != wanted)
                throw new IOException("Temporary file did not pass verification. No changes made.");
            commit(temp);
            created = false;
        }
        finally { if (created) File.Delete(temp); }
    }
}
