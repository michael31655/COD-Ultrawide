using System;
using System.IO;
using System.Security.Cryptography;

[assembly: System.Reflection.AssemblyTitle("Call of Duty 2 Ultrawide")]
[assembly: System.Reflection.AssemblyProduct("COD Ultrawide - Call of Duty 2 (2005)")]
[assembly: System.Reflection.AssemblyDescription("Build 5 for Steam build 76657, campaign only.")]
[assembly: System.Reflection.AssemblyVersion("0.6.0.0")]

internal static partial class Game
{
    internal static bool MoviesActive { get { return true; } }
    const string GameFile = "gfx_d3d_x86_s.dll", SteamBuild = "76657";
    const string Original = "5B364ADCA51D945E3AF2EC321BE0646B38CB61AD129849939ACA548D4EEFA584";
    const int Size = 1851392;
    static readonly string Folder = Path.GetDirectoryName(typeof(Game).Assembly.Location);
    static readonly string Target = Path.Combine(Folder, GameFile);

    const int AspectOffset = 0x116F4;
    const int DetailOffset = 0x19BF90;
    const long StockDetail = 0x3FE6571860000000L;
    static readonly long[] Detail = {
        0x3FEAECD22C1CAAA8L,
        0x3FEB0C7B95A7F760L,
        0x3FEB1F592C24E3D6L,
        0x3FEF8D157F78E48BL,
        0x3FF088DD452D0A97L
    };
    static readonly float[] DetailRatios = { 2560f / 1080, 3440f / 1440, 3840f / 1600, 3840f / 1200, 3840f / 1080 };
    static long DetailFor(float ratio)
    {
        int i = Array.IndexOf(DetailRatios, ratio);
        return i >= 0 ? Detail[i] : BitConverter.DoubleToInt64Bits(Math.Atan(Math.Tan(BitConverter.Int64BitsToDouble(StockDetail)) * ratio * 9 / 16));
    }
    const int BaseOffset = 0x154, RelocOffset = 0x1AC000, RelocSize = 0x13694;
    const uint StockBase = 0x10000000, FreeBase = 0x40000000;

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

    const int FrameOffset = 0x12B17;
    const uint StockFrame = 0x00C80000, NoFrame = 0x80000000;
    internal static bool Borderless { get; private set; }
    internal static bool? BorderlessWanted;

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
            throw new IOException("Put " + Title.FileName + " in the Call of Duty 2 folder, beside " + GameFile + " and reopen it.");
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

    internal static int Detect()
    {
        Outdated = false;
        FovInstalled = FovOff;
        Borderless = false;
        int screen = ScreenChoice();
        byte[] bytes = Read(Target);
        if (Hash(bytes) == Original) return -1;
        float ratio = BitConverter.ToSingle(bytes, AspectOffset);
        long detail = BitConverter.ToInt64(bytes, DetailOffset);
        uint address = BitConverter.ToUInt32(bytes, BaseOffset);
        bool movie = HasMovie(bytes);
        if (movie) SetMovie(bytes, false);
        bool frameless = BitConverter.ToUInt32(bytes, FrameOffset) == NoFrame;
        if (frameless) BitConverter.GetBytes(StockFrame).CopyTo(bytes, FrameOffset);
        Set(bytes, 16f / 9f, StockDetail);
        bool moved = Rebase(bytes, StockBase);
        int fov = moved ? ReadFov(bytes) : FovOff;
        if (fov != FovOff) SetFov(bytes, FovOff);
        if (!(ratio > 16f / 9f && ratio <= 32f / 9f) || Math.Abs(BitConverter.Int64BitsToDouble(DetailFor(ratio)) - BitConverter.Int64BitsToDouble(detail)) > 1e-14 || (address != StockBase && address != FreeBase) ||
            !moved || Hash(bytes) != Original)
            throw new IOException("Unknown version or modification of " + GameFile + ". Only Steam build " + SteamBuild + " is supported.");
        FovInstalled = fov;
        Borderless = frameless;
        Outdated = address == StockBase || !movie || (!Title.FovReady && fov != FovOff);
        int index = SizeFor(ratio);
        if (index >= 0) return index;
        Outdated = true;
        return screen;
    }

    internal static void Change(int expected, int selection)
    {
        if (selection < -1 || selection >= Choices.Length) throw new ArgumentOutOfRangeException("selection");
        if (Fov != FovKeep && Fov != FovOff && !FovFits(Fov)) throw new ArgumentOutOfRangeException("Fov");
        if (Running.Named("CoD2SP_s"))
            throw new IOException("Close Call of Duty 2 before making changes.");
        if (Detect() != expected) throw new IOException("The game file changed. Reopen the installer.");
        CheckSettingsWritable();
        bool old = Outdated, frameless = BorderlessWanted ?? Borderless;
        int fov = !Title.FovReady ? FovOff : Fov == FovKeep ? FovInstalled : Fov;
        if (selection != expected || old || (selection >= 0 && (fov != FovInstalled || frameless != Borderless)))
            Named(GameFile, delegate
            {
                ChangeFromBackup(expected, Original, delegate(byte[] output)
                {
                    if (selection < 0) return;
                    Set(output, Choices[selection].Ratio, DetailFor(Choices[selection].Ratio));
                    SetMovie(output, true);
                    SetFov(output, fov);
                    if (frameless) BitConverter.GetBytes(NoFrame).CopyTo(output, FrameOffset);
                    if (!Rebase(output, FreeBase)) throw new IOException("Unexpected relocation table. No changes made.");
                }, delegate { return Detect() == expected; });
            });
        Detect();
        if (selection < 0) UndoSettings(); else ApplySettings(selection);
    }

    static void Named(string file, Action action)
    {
        try { action(); }
        catch (UnauthorizedAccessException) { throw Blocked(file); }
        catch (IOException ex)
        {
            int code = System.Runtime.InteropServices.Marshal.GetHRForException(ex) & 0xFFFF;
            if (code == 32 || code == 33 || code == 1175) throw Blocked(file);
            throw;
        }
    }

    static IOException Blocked(string file)
    {
        return new IOException("Windows would not change " + file +
            ". It may be in use or read-only, or this folder may not allow changes. Close the game, then try again.");
    }
}
