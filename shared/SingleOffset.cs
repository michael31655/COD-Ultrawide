using System;
using System.Diagnostics;
using System.IO;
using System.Security.Cryptography;
using System.Text.RegularExpressions;

internal static partial class Game
{
    const string GameFile = ProcessName + ".exe";
    // Resolve from this assembly, never from a shortcut's working directory.
    static readonly string Folder = Path.GetDirectoryName(typeof(Game).Assembly.Location);
    static readonly string Target = Path.Combine(Folder, GameFile);

    internal static int Preferred()
    {
#if BO2 || GHOSTS
        // No profile parsing for these games. Leave the resolution choice to the player.
        return Choices.Length - 1;
#else
        try
        {
            string cfg = Path.Combine(Folder, "players", "config.cfg");
            if (File.Exists(cfg) && new FileInfo(cfg).Length < 1048576)
            {
                Match m = Regex.Match(File.ReadAllText(cfg), @"(?im)^\s*seta\s+r_mode\s+""(\d{3,5})x(\d{3,5})""");
                if (m.Success)
                {
                    float value = (float)int.Parse(m.Groups[1].Value) / int.Parse(m.Groups[2].Value);
                    for (int i = 0; i < Choices.Length; i++)
                        if (Choices[i].Ratio == value) return i;
                }
            }
        }
        catch (IOException) { }
        catch (UnauthorizedAccessException) { }
        return Choices.Length - 1;
#endif
    }

    static string Hash(byte[] bytes)
    {
        using (SHA256 sha = SHA256.Create())
            return BitConverter.ToString(sha.ComputeHash(bytes)).Replace("-", "");
    }

    static byte[] Read(string file)
    {
        FileInfo info = new FileInfo(file);
        if (!info.Exists)
            throw new IOException("Place " + PatcherName + " in the same folder as " + GameFile + ", then reopen it.");
        if ((info.Attributes & FileAttributes.ReparsePoint) != 0)
            throw new IOException("Use the actual game files in this folder. File links are unsupported.");
        if (info.Length != Size)
            throw new IOException("Unexpected file size for " + info.Name + ". Requires Steam build " + SteamBuild + ".");
        return File.ReadAllBytes(file);
    }

    static void SetRatio(byte[] bytes, float ratio)
    {
        // Only the renderer constant. On MW2 the table at 0x3661D0 is unrelated.
        Buffer.BlockCopy(BitConverter.GetBytes(ratio), 0, bytes, Offset, 4);
    }

    // Accept only a known preset (including the first 32:9 patch) or stock.
    // Check every other byte against the original build by normalizing in memory.
    internal static int Detect()
    {
        byte[] bytes = Read(Target);
        float value = BitConverter.ToSingle(bytes, Offset);
        int index = Array.FindIndex(Choices, p => p.Ratio == value);
        SetRatio(bytes, 16f / 9f);
#if MW2
        bool movies = HasMovies(bytes);
        if (movies && index < 0)
            throw new IOException("Unknown version or incomplete patch. No changes made.");
        SetMovies(bytes, false);
#endif
        if ((index < 0 && value != 16f / 9f) || Hash(bytes) != Original)
            throw new IOException("Unknown version or modification. Only Steam build " + SteamBuild + " is supported.");
#if MW2
        MoviesActive = movies;
#endif
        return index;
    }

    internal static void Change(int expected, int selection)
    {
        if (selection < -1 || selection >= Choices.Length)
            throw new ArgumentOutOfRangeException("selection");
        if (Process.GetProcessesByName(ProcessName).Length > 0)
            throw new IOException("Close " + GameTitle + " before changing the game file.");
        if (Detect() != expected)
            throw new IOException("The game file changed. Reopen the patcher.");
#if MW2
        // The same preset still has work to do on a patch from before the movie fix.
        bool hadMovies = MoviesActive;
        if (selection == expected && (selection < 0 || hadMovies)) return;
#else
        if (selection == expected) return;
#endif

        ChangeFromBackup(expected, Original, delegate(byte[] output)
        {
            if (selection >= 0) SetRatio(output, Choices[selection].Ratio);
#if MW2
            if (selection >= 0) SetMovies(output, true);
        }, () => Detect() == expected && MoviesActive == hadMovies);
        MoviesActive = selection >= 0;
#else
        }, () => Detect() == expected);
#endif
    }
}
