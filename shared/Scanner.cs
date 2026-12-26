// Shared scanner for the two campaign patchers. Build with /define:WAW or /define:COD4.
// Check known Steam files by full hash and expected location. Retain the scanner for other sizes.
using System;
using System.Diagnostics;
using System.IO;
using System.Security.Cryptography;
using System.Text;

internal static partial class Game
{
    static readonly string Folder = Path.GetDirectoryName(typeof(Game).Assembly.Location);
    static readonly string Target = Path.Combine(Folder, GameFile);
    const float Stock = 16f / 9f;
    static string observed, observedOriginal;
    internal static bool RestoreOnly { get; private set; }
    internal static string ProfileMessage { get; private set; }

    internal static int Preferred() { return Choices.Length - 1; }

    static string Hash(byte[] data)
    {
        using (SHA256 sha = SHA256.Create())
            return BitConverter.ToString(sha.ComputeHash(data));
    }

    static byte[] Read(string file)
    {
        FileInfo info = new FileInfo(file);
#if COD4
        if (!info.Exists)
            throw new IOException("Place COD4-Ultrawide-patcher.exe beside iw3sp.exe in the original 2007 game folder.");
        if ((info.Attributes & FileAttributes.ReparsePoint) != 0)
            throw new IOException("File links are unsupported. Use the original game file and backup.");
        if (info.Length < 1024 || info.Length > 64 * 1024 * 1024)
            throw new IOException("Unexpected file size. Use an unmodified COD4 single-player EXE.");
#else
        if (!info.Exists)
            throw new IOException("Place WaW-Ultrawide-patcher.exe in the same folder as CoDWaW.exe and reopen it.");
        if ((info.Attributes & FileAttributes.ReparsePoint) != 0)
            throw new IOException("File links are unsupported. Use the original game file and backup.");
        if (info.Length < 1024 || info.Length > 64 * 1024 * 1024)
            throw new IOException("Unexpected file size. Use an unmodified World at War single-player EXE.");
#endif
        return File.ReadAllBytes(file);
    }

    static void Require(bool condition)
    {
#if COD4
        if (!condition) throw new IOException("Unrecognized file. Use the original 32-bit COD4 (2007) single-player EXE.");
#else
        if (!condition) throw new IOException("Unrecognized file. This test build requires a 32-bit World at War single-player EXE.");
#endif
    }

    // Only consider aligned floats in initialized, non-executable data. A renderer
    // candidate needs both other display ratios nearby. Never replace every match.
    static int Locate(byte[] bytes, out bool uncertain)
    {
        int pe = BitConverter.ToInt32(bytes, 60);
        Require(bytes[0] == 'M' && bytes[1] == 'Z' && pe >= 64 && pe <= bytes.Length - 26);
        Require(BitConverter.ToInt32(bytes, pe) == 0x4550 &&
                BitConverter.ToUInt16(bytes, pe + 4) == 0x14c &&
                BitConverter.ToUInt16(bytes, pe + 24) == 0x10b &&
                (BitConverter.ToUInt16(bytes, pe + 22) & 0x2002) == 2);
        int count = BitConverter.ToUInt16(bytes, pe + 6);
        int optional = BitConverter.ToUInt16(bytes, pe + 20);
        int table = pe + 24 + optional;
        Require(count > 0 && count <= 96 && optional >= 96 && table + 40 * count <= bytes.Length);
        int found = -1;
        int imageEnd = 0;
        bool aspect = false, game = false, singlePlayer = false, wrapped = false;
        for (int s = 0; s < count; s++)
        {
            int h = table + 40 * s;
            int size = BitConverter.ToInt32(bytes, h + 16);
            int start = BitConverter.ToInt32(bytes, h + 20);
            if (size == 0) continue;
            Require(start >= table + 40 * count && size > 0 && size <= bytes.Length - start);
            imageEnd = Math.Max(imageEnd, start + size);
#if WAW
            wrapped |= Encoding.ASCII.GetString(bytes, h, 8).TrimEnd('\0') == ".bind";
#endif
            uint flags = BitConverter.ToUInt32(bytes, h + 36);
            if ((flags & 0x60000060u) != 0x40000040u) continue;
            string name = Encoding.ASCII.GetString(bytes, h, 8).TrimEnd('\0');
            if (name != ".rdata" && name != ".data" && name != ".rsrc") continue;
            string strings = Encoding.ASCII.GetString(bytes, start, size);
            string markers = name == ".rsrc" ? strings + "\0" + Encoding.Unicode.GetString(bytes, start, size) : strings;
#if COD4
            game |= IsCod4(markers);
            singlePlayer |= markers.IndexOf("iw3sp.exe\0", StringComparison.OrdinalIgnoreCase) >= 0;
#else
            game |= IsWaW(markers);
            singlePlayer |= markers.IndexOf("CoDWaW.exe\0", StringComparison.OrdinalIgnoreCase) >= 0;
#endif
            if (name == ".rsrc") continue;
            aspect |= strings.IndexOf("r_aspectRatio\0", StringComparison.OrdinalIgnoreCase) >= 0;
            int end = start + size;
            for (int i = (start + 3) & ~3; i <= end - 4; i += 4)
            {
                if (BitConverter.ToSingle(bytes, i) != Stock) continue;
                bool standard = false, wide = false;
                for (int j = Math.Max((start + 3) & ~3, i - 512); j <= Math.Min(end - 4, i + 512); j += 4)
                {
                    float neighbor = BitConverter.ToSingle(bytes, j);
                    standard |= neighbor == 4f / 3f;
                    wide |= neighbor == 16f / 10f;
                }
                if (!standard || !wide) continue;
#if COD4
                if (IsRatioTable(bytes, start, end, i)) continue;
#endif
                if (found != -1) throw new IOException("Multiple possible aspect ratios found. This test build cannot safely choose one.");
                found = i;
            }
        }
        Require(game && aspect);
        if (found < 0)
            throw new IOException("No supported 16:9 data layout found. Check for a missing backup or an unsupported game version.");
        // A changed length must not turn a known Steam layout into a generic
        // scanner match. A title or MP filename alone does not identify SP.
        uncertain = bytes.Length != SteamSize &&
            (imageEnd == SteamSize || found == SteamOffset || !singlePlayer || wrapped);
        return found;
    }

#if WAW
    static bool IsWaW(string text)
    {
        return text.IndexOf("CoDWaW", StringComparison.OrdinalIgnoreCase) >= 0 ||
               text.IndexOf("World at War", StringComparison.OrdinalIgnoreCase) >= 0;
    }
#endif

    sealed class Snapshot
    {
        internal int Offset, Index;
        internal bool RestoreOnly;
        internal string CurrentHash, OriginalHash;
    }

    static Snapshot Inspect()
    {
        byte[] current = Read(Target);
        string path = ExistingBackup;
        bool hasBackup = File.Exists(path);
        byte[] original = hasBackup ? Read(path) : current;
        if (current.Length != original.Length) throw new IOException("Backup size mismatch. Check the game version.");
        string currentHash = Hash(current), originalHash = Hash(original);
        bool knownSize = original.Length == SteamSize;
        if (!hasBackup && knownSize && Array.Exists(Choices, p => p.Ratio == BitConverter.ToSingle(current, SteamOffset)))
            throw MissingBackup();
        if (knownSize && originalHash.Replace("-", "") != SteamHash)
            throw new IOException("Unexpected game file or backup for Steam build " + SteamBuild +
                ". Check the original backup and game version.");
        bool uncertain;
        int offset = Locate(original, out uncertain);
        if (knownSize && offset != SteamOffset)
            throw new IOException("Unexpected location for the aspect ratio. No files changed.");
        float value = BitConverter.ToSingle(current, offset);
        int index = Array.FindIndex(Choices, p => p.Ratio == value);
        if (value != Stock && index < 0) throw new IOException("Unrecognized aspect ratio. Check the game and backup.");
        if (current != original)
        {
            Buffer.BlockCopy(BitConverter.GetBytes(Stock), 0, current, offset, 4);
            if (Hash(current) != originalHash)
                throw new IOException("Game and backup differ outside the ratio. No files changed.");
        }
        // Older scanners could patch these ambiguous files. A matching original
        // can still undo that change after the full normalized comparison above.
        if (uncertain && !hasBackup)
            throw new IOException("Unrecognized single-player file or changed Steam layout. Verify the game files in Steam.");
        ProfileMessage = knownSize
#if COD4
            ? "Steam build " + SteamBuild + " verified. Use Auto or Wide 16:9. The patch backs up iw3sp.exe and adds ddraw.dll for the movies. Restore before playing multiplayer."
#else
            ? "Steam build " + SteamBuild + " found. Install adds one mod file, faultrep.dll, to this folder. The game EXE is not changed. Remove deletes the mod file."
#endif
            : "Unverified version. The scanner found a possible ratio. Use Restore original if the image looks wrong.";
        return new Snapshot { Offset = offset, Index = index, RestoreOnly = uncertain,
            CurrentHash = currentHash, OriginalHash = originalHash };
    }

    internal static int Detect()
    {
        Snapshot state = Inspect();
        RestoreOnly = state.RestoreOnly;
        observed = state.CurrentHash;
        observedOriginal = state.OriginalHash;
#if WAW
        SteamMode = observedOriginal.Replace("-", "") == SteamHash;
        OldPatch = SteamMode && state.Index >= 0;
        if (SteamMode && !OldPatch) return RatioPreset();
#else
        DetectMovies(observedOriginal.Replace("-", "") == SteamHash);
#endif
        return state.Index;
    }

    internal static void Change(int expected, int selection)
    {
        if (selection < -1 || selection >= Choices.Length) throw new ArgumentOutOfRangeException("selection");
#if COD4
        if (Process.GetProcessesByName("iw3sp").Length != 0)
            throw new IOException("Close COD4 before making changes.");
#else
        if (Process.GetProcessesByName("CoDWaW").Length != 0)
            throw new IOException("Close World at War before making changes.");
#endif
        Snapshot state = Inspect();
#if WAW
        if (state.OriginalHash.Replace("-", "") == SteamHash)
        {
            if (state.CurrentHash != observed || Detect() != expected)
                throw new IOException("The game file changed. Reopen the patcher.");
            // Undo an older file edit first. The game needs its original EXE to start.
            if (OldPatch)
                ChangeFromBackup(state.Index, state.OriginalHash, output => { },
                    () => Hash(Read(Target)) == state.CurrentHash);
            SetRatioFile(selection);
            if (Detect() != selection)
                throw new IOException("The mod file did not verify. Click Remove mod and try again.");
            return;
        }
#endif
        if (state.Index != expected || state.CurrentHash != observed)
            throw new IOException("The game file changed. Reopen the patcher.");
        if (state.RestoreOnly && selection >= 0)
            throw new IOException("Only Restore original is available for this older, unverified patch.");
#if COD4
        bool steam = state.OriginalHash.Replace("-", "") == SteamHash;
        // Remove the movie file first and add it last, so it is never there without the ratio.
        DetectMovies(steam);
        if (selection < 0 && MovieFile) SetMovieFile(false);
        if (selection == expected)
        {
            if (selection >= 0 && steam) SetMovieFile(true);
            return;
        }
#else
        if (selection == expected) return;
#endif
        ChangeFromBackup(expected, state.OriginalHash, delegate(byte[] output)
        {
            if (selection >= 0)
                Buffer.BlockCopy(BitConverter.GetBytes(Choices[selection].Ratio), 0, output, state.Offset, 4);
        }, () => Hash(Read(Target)) == state.CurrentHash);
        observed = Hash(Read(Target));
#if COD4
        if (selection >= 0 && steam) SetMovieFile(true);
#endif
    }
}
