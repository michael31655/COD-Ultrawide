using System;
using System.IO;
using System.Security.Cryptography;
using System.Text.RegularExpressions;

internal static partial class Game
{
    const string GameFile = ProcessName + ".exe";
    static readonly string Folder = Path.GetDirectoryName(typeof(Game).Assembly.Location);
    static readonly string Target = Path.Combine(Folder, GameFile);

    internal static int Preferred()
    {
#if BO2 || GHOSTS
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
            throw new IOException("Put " + PatcherName + " in the same folder as " + GameFile + " and reopen it.");
        if ((info.Attributes & FileAttributes.ReparsePoint) != 0)
            throw new IOException("Use the actual game files in this folder. File links are unsupported.");
        if (info.Length != Size)
            throw new IOException("Unexpected file size for " + info.Name + ". Requires Steam build " + SteamBuild + ".");
        return File.ReadAllBytes(file);
    }

    static void SetRatio(byte[] bytes, float ratio)
    {
        Buffer.BlockCopy(BitConverter.GetBytes(ratio), 0, bytes, Offset, 4);
    }

    internal static int Detect()
    {
        byte[] bytes = Read(Target);
        float value = BitConverter.ToSingle(bytes, Offset);
        int index = Array.FindIndex(Choices, p => p.Ratio == value);
#if GHOSTS && !GHOSTS_TEST
        int field = StackField(bytes);
        ulong stack = field < 0 || field > 4096 ? 0 : Stack(bytes);
        Normalize(bytes);
#endif
        SetRatio(bytes, 16f / 9f);
#if MW2
        bool movies = HasEdits(bytes, MovieEdits), edges = HasEdits(bytes, EdgeEdits);
        if ((movies || edges) && index < 0)
            throw new IOException("Unknown version or incomplete patch. No changes made.");
        SetEdits(bytes, MovieEdits, false);
        SetEdits(bytes, EdgeEdits, false);
        int fov = ReadFov(bytes);
        if (fov != 0 && index < 0)
            throw new IOException("Unknown version or incomplete patch. No changes made.");
        SetFov(bytes, 0);
#endif
        if ((index < 0 && value != 16f / 9f) || Hash(bytes) != Original)
            throw new IOException("Unknown version or modification. Only Steam build " + SteamBuild + " is supported.");
#if MW2
        MoviesActive = movies;
        EdgesActive = edges;
        FovActive = fov;
#elif GHOSTS && !GHOSTS_TEST
        StackActive = stack >= 1048576;
        StackChanged = stack != StockStack;
        movieRatio = value;
        DetectMovies(true);
        if (index < 0) MoviesActive = !MovieFile;
#endif
        return index;
    }

#if MW2
    internal static int FovActive { get; private set; }

    internal static void Change(int expected, int selection)
    {
        ChangeWithFov(expected, selection, selection < 0 ? 0 : FovActive);
    }

    internal static void ChangeWithFov(int expected, int selection, int fov)
    {
        if (fov != 0 && (selection < 0 || fov < FovMinimum || fov > FovMaximum))
            throw new ArgumentOutOfRangeException("fov");
#else
    internal static void Change(int expected, int selection)
    {
#endif
        if (selection < -1 || selection >= Choices.Length)
            throw new ArgumentOutOfRangeException("selection");
        if (Running.Named(ProcessName))
            throw new IOException("Close " + GameTitle + " before changing the game file.");
#if GHOSTS && !GHOSTS_TEST
        if (Running.Named("iw6mp64_ship")) throw new IOException("Close Ghosts multiplayer first.");
#endif
        if (Detect() != expected)
            throw new IOException("The game file changed. Reopen the patcher.");
#if GHOSTS && !GHOSTS_TEST
        bool stackActive = StackActive, exeDone = selection == expected && (selection < 0 ? !StackChanged : StackActive);
        if (exeDone && (selection < 0 ? !MovieFile : MoviesActive && FovWanted == FovInstalled)) return;
        if (selection < 0) SetMovieFile(false);
        if (!exeDone)
            ChangeFromBackup(expected, Original, delegate(byte[] output)
            {
                if (selection < 0) return;
                SetRatio(output, Choices[selection].Ratio);
                SetStack(output, WantedStack);
            }, () => Detect() == expected && StackActive == stackActive);
        if (selection < 0) return;
        movieRatio = Choices[selection].Ratio;
        SetMovieFile(true);
    }
#else
#if MW2
        bool hadMovies = MoviesActive, hadEdges = EdgesActive;
        int hadFov = FovActive;
        if (selection == expected && (selection < 0 || hadMovies && hadEdges && fov == hadFov)) return;
#else
        if (selection == expected) return;
#endif

        ChangeFromBackup(expected, Original, delegate(byte[] output)
        {
            if (selection >= 0) SetRatio(output, Choices[selection].Ratio);
#if MW2
            if (selection >= 0)
            {
                SetEdits(output, MovieEdits, true);
                SetEdits(output, EdgeEdits, true);
            }
            SetFov(output, fov);
        }, () => Detect() == expected && MoviesActive == hadMovies && EdgesActive == hadEdges && FovActive == hadFov);
        MoviesActive = EdgesActive = selection >= 0;
        FovActive = fov;
#else
        }, () => Detect() == expected);
#endif
    }
#endif
}
