// Build 5, intro movies confirmed in game. Test build 3 was confirmed in game in short tests at 5120 x 1440; since then
// the installer was improved and movies got their 4:3 shape. Changes gfx_d3d_x86_s.dll, the campaign renderer of Call of Duty 2 (2005),
// and a few lines in the campaign's own config.cfg. CoD2SP_s.exe and multiplayer are never written.
// Compile with build.ps1 in this folder, together with shared/Backup.cs. Config handling is in Settings.cs.
using System;
using System.Diagnostics;
using System.IO;
using System.Security.Cryptography;

[assembly: System.Reflection.AssemblyTitle("Call of Duty 2 Ultrawide")]
[assembly: System.Reflection.AssemblyProduct("COD Ultrawide - Call of Duty 2 (2005)")]
[assembly: System.Reflection.AssemblyDescription("Build 5 for Steam build 76657, campaign only.")]
[assembly: System.Reflection.AssemblyVersion("0.5.0.0")]

internal static partial class Game
{
    const string GameFile = "gfx_d3d_x86_s.dll", SteamBuild = "76657";
    const string Original = "5B364ADCA51D945E3AF2EC321BE0646B38CB61AD129849939ACA548D4EEFA584";
    const int Size = 1851392;
    static readonly string Folder = Path.GetDirectoryName(typeof(Game).Assembly.Location);
    static readonly string Target = Path.Combine(Folder, GameFile);

    // R_SetVidAspect, VA 0x10011670: "mov dword ptr [0x101D4CB8], 0x3FE38E39" at VA 0x100116EE.
    // Auto (any screen wider than 16:10) and Wide 16:9 both reach this one instruction.
    const int AspectOffset = 0x116F4;
    // VA 0x1019BF90, a double with one reference (0x10025BB6): the 40 degree half angle that model
    // detail is scaled against. A wider view lowers detail, so at 32:9 far objects would lose
    // detail and vanish at half the 16:9 distance. These angles keep the 16:9 distances:
    // atan(tan(40 degrees) * ratio / (16/9)), in the order of DetailRatios.
    const int DetailOffset = 0x19BF90;
    const long StockDetail = 0x3FE6571860000000L;
    static readonly long[] Detail = {
        0x3FEAECD22C1CAAA8L, // 2560 x 1080
        0x3FEB0C7B95A7F760L, // 3440 x 1440
        0x3FEB1F592C24E3D6L, // 3840 x 1600
        0x3FEF8D157F78E48BL, // 3840 x 1200
        0x3FF088DD452D0A97L  // 3840 x 1080
    };
    static readonly float[] DetailRatios = { 2560f / 1080, 3440f / 1440, 3840f / 1600, 3840f / 1200, 3840f / 1080 };
    static long DetailFor(float ratio) // the listed number, so those files never change, else worked out
    {
        int i = Array.IndexOf(DetailRatios, ratio);
        return i >= 0 ? Detail[i] : BitConverter.DoubleToInt64Bits(Math.Atan(Math.Tan(BitConverter.Int64BitsToDouble(StockDetail)) * ratio * 9 / 16));
    }
    // On a video restart the game unloads this DLL and loads it again while the renderer's second thread
    // is still waiting inside it. That only works if the DLL returns to the same address. Its preferred
    // address, 0x10000000, is normally taken by the game's own memory, so Windows picks a new one each time
    // and the thread wakes up in unmapped memory. 0x40000000 is normally free, both times.
    const int BaseOffset = 0x154, RelocOffset = 0x1AC000, RelocSize = 0x13694;
    const uint StockBase = 0x10000000, FreeBase = 0x40000000;

    // Movies. The game copies each movie picture to the screen stretched to its full width, and before the black it has
    // just filled the screen with, so that lands on top. The call at VA 0x1002F681 now goes to the bytes below, placed in
    // unused zeros behind the DLL's code: draw what waits, keep the movie at 4:3, black sides. Source: mod/movie.s.
    const int MovieCallOffset = 0x2F682, MovieOffset = 0x10B500;
    const int StockMovieCall = 0x2F510 - 0x2F686, NewMovieCall = MovieOffset - 0x2F686;
    static readonly byte[] Movie = {
        0x60, 0xE8, 0x00, 0x00, 0x00, 0x00, 0x5D, 0x8B, 0x85, 0xCA, 0x0A, 0x60, 0x00, 0x0B, 0x85, 0xDA, 0x0A, 0x60, 0x00, 0x74,
        0x08, 0x8D, 0x85, 0x0A, 0xF8, 0xF2, 0xFF, 0xFF, 0xD0, 0x8B, 0x44, 0x24, 0x30, 0x8D, 0x04, 0x85, 0x00, 0x00, 0x00, 0x00,
        0x99, 0x6A, 0x03, 0x59, 0xF7, 0xF9, 0x89, 0xC7, 0x8B, 0x74, 0x24, 0x2C, 0x29, 0xFE, 0x7E, 0x40, 0xD1, 0xEE, 0x8B, 0x44,
        0x24, 0x24, 0x8B, 0x54, 0x24, 0x28, 0x8B, 0x4C, 0x24, 0x30, 0x01, 0xD1, 0x8B, 0x5C, 0x24, 0x2C, 0x01, 0xC3, 0x51, 0x53,
        0x52, 0x8D, 0x1C, 0x30, 0x01, 0xFB, 0x53, 0x51, 0x8D, 0x1C, 0x30, 0x53, 0x52, 0x50, 0x89, 0xE3, 0xE8, 0x19, 0x00, 0x00,
        0x00, 0x83, 0xC3, 0x10, 0xE8, 0x11, 0x00, 0x00, 0x00, 0x83, 0xC4, 0x20, 0x01, 0x74, 0x24, 0x24, 0x89, 0x7C, 0x24, 0x2C,
        0x61, 0xE9, 0x92, 0x3F, 0xF2, 0xFF, 0x8B, 0x85, 0xF2, 0x66, 0x0C, 0x00, 0x68, 0x00, 0x00, 0x00, 0xFF, 0x53, 0xFF, 0xB5,
        0x1E, 0x93, 0x0C, 0x00, 0x50, 0x8B, 0x00, 0xFF, 0x90, 0x8C, 0x00, 0x00, 0x00, 0xC3
    };
    static bool HasMovie(byte[] bytes)
    {
        for (int i = 0; i < Movie.Length; i++) if (bytes[MovieOffset + i] != Movie[i]) return false;
        return BitConverter.ToInt32(bytes, MovieCallOffset) == NewMovieCall;
    }
    static void SetMovie(byte[] bytes, bool on)
    {
        BitConverter.GetBytes(on ? NewMovieCall : StockMovieCall).CopyTo(bytes, MovieCallOffset);
        if (on) Movie.CopyTo(bytes, MovieOffset); else Array.Clear(bytes, MovieOffset, Movie.Length);
    }

    // Files from test build 1 have the numbers but not the new address, those before build 5 not the movies.
    internal static bool Outdated { get; private set; }

    static string Hash(byte[] bytes)
    {
        using (SHA256 sha = SHA256.Create())
            return BitConverter.ToString(sha.ComputeHash(bytes)).Replace("-", "");
    }

    static byte[] Read(string file)
    {
        FileInfo info = new FileInfo(file);
        if (!info.Exists)
            throw new IOException("Place COD2-Ultrawide-patcher.exe in the Call of Duty 2 folder, beside " + GameFile + ", then reopen it.");
        if ((info.Attributes & FileAttributes.ReparsePoint) != 0)
            throw new IOException("Use the actual game files in this folder. File links are unsupported.");
        if (info.Length != Size)
            throw new IOException("Unexpected file size for " + info.Name + ". Requires Steam build " + SteamBuild + ".");
        return File.ReadAllBytes(file);
    }

    static void Set(byte[] bytes, float ratio, long detail)
    {
        BitConverter.GetBytes(ratio).CopyTo(bytes, AspectOffset);
        BitConverter.GetBytes(detail).CopyTo(bytes, DetailOffset);
    }

    // The same change Windows makes in memory when it loads the DLL at another address: add the distance to
    // every address listed in the file's own relocation table. In this file, offsets equal relative addresses.
    // Returns false if the table is not the expected one, so a damaged file is never written.
    static bool Rebase(byte[] bytes, uint to)
    {
        uint delta = unchecked(to - BitConverter.ToUInt32(bytes, BaseOffset));
        BitConverter.GetBytes(to).CopyTo(bytes, BaseOffset);
        int at = RelocOffset, end = RelocOffset + RelocSize;
        while (at + 8 <= end)
        {
            int page = BitConverter.ToInt32(bytes, at), length = BitConverter.ToInt32(bytes, at + 4);
            if (length == 0) break;
            if (length < 8 || at + length > end || page < 0) return false;
            for (int i = at + 8; i + 2 <= at + length; i += 2)
            {
                int entry = BitConverter.ToUInt16(bytes, i), place = page + (entry & 0xFFF);
                if (entry >> 12 == 0) continue;
                if (entry >> 12 != 3 || place + 4 > RelocOffset) return false;
                BitConverter.GetBytes(unchecked(BitConverter.ToUInt32(bytes, place) + delta)).CopyTo(bytes, place);
            }
            at += length;
        }
        return true;
    }

    // -1 is the original, otherwise the size's place in the list. Every byte is accounted for or the file is refused.
    internal static int Detect()
    {
        Outdated = false;
        int screen = ScreenChoice(); // puts this screen's size in the list
        byte[] bytes = Read(Target);
        if (Hash(bytes) == Original) return -1;
        float ratio = BitConverter.ToSingle(bytes, AspectOffset);
        long detail = BitConverter.ToInt64(bytes, DetailOffset);
        uint address = BitConverter.ToUInt32(bytes, BaseOffset);
        bool movie = HasMovie(bytes);
        if (movie) SetMovie(bytes, false);
        Set(bytes, 16f / 9f, StockDetail);
        if (!(ratio > 16f / 9f && ratio <= 32f / 9f) || Math.Abs(BitConverter.Int64BitsToDouble(DetailFor(ratio)) - BitConverter.Int64BitsToDouble(detail)) > 1e-14 || (address != StockBase && address != FreeBase) ||
            !Rebase(bytes, StockBase) || Hash(bytes) != Original)
            throw new IOException("Unknown version or modification of " + GameFile + ". Only Steam build " + SteamBuild + " is supported.");
        Outdated = address == StockBase || !movie;
        int index = SizeFor(ratio);
        if (index >= 0) return index;
        Outdated = true; // made for a size that is neither in the settings nor on this screen
        return screen;
    }

    internal static void Change(int expected, int selection)
    {
        if (selection < -1 || selection >= Choices.Length) throw new ArgumentOutOfRangeException("selection");
        if (Process.GetProcessesByName("CoD2SP_s").Length != 0)
            throw new IOException("Close Call of Duty 2 before making changes.");
        if (Detect() != expected) throw new IOException("The game file changed. Reopen the installer.");
        CheckSettingsWritable(); // before anything changes
        bool old = Outdated;
        if (selection != expected || old)
            Named(GameFile, delegate
            {
                ChangeFromBackup(expected, Original, delegate(byte[] output)
                {
                    if (selection < 0) return;
                    Set(output, Choices[selection].Ratio, DetailFor(Choices[selection].Ratio));
                    SetMovie(output, true);
                    if (!Rebase(output, FreeBase)) throw new IOException("Unexpected relocation table. No changes made.");
                }, delegate { return Detect() == expected; });
            });
        Detect();
        if (selection < 0) UndoSettings(); else ApplySettings(selection);
    }

    // Windows' own messages for these cases do not say which file is meant.
    static void Named(string file, Action action)
    {
        try { action(); }
        catch (UnauthorizedAccessException) { throw Blocked(file); }
        catch (IOException ex)
        {
            int code = System.Runtime.InteropServices.Marshal.GetHRForException(ex) & 0xFFFF;
            if (code == 32 || code == 33 || code == 1175) throw Blocked(file); // in use, locked, or cannot be replaced
            throw;
        }
    }

    static IOException Blocked(string file)
    {
        return new IOException("Windows would not change " + file +
            ". It may be in use or read-only, or this folder may not allow changes. Close the game, then try again.");
    }
}
