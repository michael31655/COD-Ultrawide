using System;
using System.IO;
using System.Security.Cryptography;
using System.Text.RegularExpressions;

[assembly: System.Reflection.AssemblyTitle("Modern Warfare 3 Ultrawide")]
[assembly: System.Reflection.AssemblyProduct("COD Ultrawide - Modern Warfare 3 (2011)")]
[assembly: System.Reflection.AssemblyDescription("Campaign aspect ratio and HUD patcher for iw5sp.exe, Steam build 24615914.")]
[assembly: System.Reflection.AssemblyVersion("1.2.0.0")]

internal static partial class Game
{
    static readonly string Folder = Path.GetDirectoryName(typeof(Game).Assembly.Location);
    static readonly string Target = Path.Combine(Folder, "iw5sp.exe");
    const string SteamBuild = "24615914";
    const string Original = "A97D2BBC7E495E4CF1A3B7E9A021E25B2C7B461D63F2B88D3CFE8782E8DC1023";
    const int Size = 5625400;
    const int OffsetExplicit = 0x1BCEF3, OffsetAuto = 0x1BCFDC;

    internal static int Preferred()
    {
        try
        {
            string cfg = Path.Combine(Folder, "players2", "config.cfg");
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
            throw new IOException("Put the MW3 patcher in the same folder as iw5sp.exe and reopen it.");
        if ((info.Attributes & FileAttributes.ReparsePoint) != 0)
            throw new IOException("Use the actual game files in this folder. File links are unsupported.");
        if (info.Length != Size)
            throw new IOException("Unexpected file size for " + info.Name + ". Requires Steam build 24615914.");
        return File.ReadAllBytes(file);
    }

    static void SetRatio(byte[] bytes, float ratio)
    {
        byte[] value = BitConverter.GetBytes(ratio);
        Buffer.BlockCopy(value, 0, bytes, OffsetExplicit, 4);
        Buffer.BlockCopy(value, 0, bytes, OffsetAuto, 4);
    }

    const int HudOperand = 0x8CF0F;
    const int StockDivisor = 0x3F7EC8 - 0x8DB13;
    const int ActiveDivisor = 0x64FE6C - 0x8DB13;
    internal static bool HudActive { get; private set; }
    internal static int FovActive { get; private set; }

    static readonly string[] MovieEdits =
    {
        "1A0AFB 8b05776f6e01 8b057b6f6e01",
        "1A0B35 8b05416f6e01 8b053d6f6e01",
        "1A0B6D f30f59052b6f6e01 f30f590553672500",
        "1A0B8E f30f5e0532672500 f30f5e050a6f6e01",
        "1A0B75 410f28d2 410f28da",
        "1A0BC2 410f28d9 410f28d1",
        "1A0BDC 410f28d9 410f28d1",
        "1A0BE5 410f28d2 410f28da",
        "1A0BEE 0f57c0 0f57c9",
        "1A0BFF 0f28ce 0f28c6",
        "1A0C1E 410f28db 410f28d3",
        "1A0C27 410f28d2 410f28da",
        "1A0C32 410f28c9 410f28c1",
        "1A0C3B 0f57c0 0f57c9",
    };

    static int Inspect(out bool hud, out bool movies, out int fov)
    {
        byte[] bytes = Read(Target);
        float value = BitConverter.ToSingle(bytes, OffsetExplicit);
        int index = Array.FindIndex(Choices, p => p.Ratio == value);
        int operand = BitConverter.ToInt32(bytes, HudOperand);
        hud = operand == ActiveDivisor;
        movies = HasMovies(bytes);
        fov = ReadFov(bytes);
        if (BitConverter.ToSingle(bytes, OffsetAuto) != value ||
            (index < 0 && (value != 16f / 9f || hud || movies || fov != 0)) ||
            (!hud && operand != StockDivisor))
            throw new IOException("Unknown version or incomplete MW3 patch. No changes made.");
        SetRatio(bytes, 16f / 9f);
        BitConverter.GetBytes(StockDivisor).CopyTo(bytes, HudOperand);
        SetMovies(bytes, false);
        SetFov(bytes, 0);
        if (Hash(bytes) != Original)
            throw new IOException("Unknown version or modification. Only Steam build 24615914 is supported.");
        return index;
    }

    internal static int Detect()
    {
        bool hud, movies;
        int fov;
        int index = Inspect(out hud, out movies, out fov);
        HudActive = hud;
        MoviesActive = movies;
        FovActive = fov;
        return index;
    }

    internal static void Change(int expected, int selection)
    {
        ChangeWithFov(expected, selection, selection < 0 ? 0 : FovActive);
    }

    internal static void ChangeWithFov(int expected, int selection, int fov)
    {
        if (selection < -1 || selection >= Choices.Length)
            throw new ArgumentOutOfRangeException("selection");
        if (fov != 0 && (selection < 0 || fov < FovMinimum || fov > FovMaximum))
            throw new ArgumentOutOfRangeException("fov");
        if (Running.Named("iw5sp"))
            throw new IOException("Close MW3 before changing the game file.");
        bool wasHud = HudActive, hadMovies = MoviesActive;
        int hadFov = FovActive;
        Func<bool> unchanged = delegate {
            bool actual, movies;
            int number;
            return Inspect(out actual, out movies, out number) == expected && actual == wasHud && movies == hadMovies && number == hadFov;
        };
        if (!unchanged()) throw new IOException("The game file changed. Reopen the patcher.");
        if (selection == -1 && expected == -1) return;
        ChangeFromBackup(expected, Original, delegate(byte[] output)
        {
            if (selection < 0) return;
            SetRatio(output, Choices[selection].Ratio);
            SetMovies(output, true);
            SetFov(output, fov);
            BitConverter.GetBytes(ActiveDivisor).CopyTo(output, HudOperand);
        }, unchanged);
        HudActive = MoviesActive = selection >= 0;
        FovActive = fov;
    }
}
