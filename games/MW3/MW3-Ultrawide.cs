// Compile together with the shared sources and /define:MW3.
// Verified build profile with fixed offsets and a known hash, like the MW2 target.
using System;
using System.Diagnostics;
using System.IO;
using System.Security.Cryptography;
using System.Text.RegularExpressions;

[assembly: System.Reflection.AssemblyTitle("MW3 Ultrawide")]
[assembly: System.Reflection.AssemblyProduct("COD Ultrawide - Modern Warfare 3")]
[assembly: System.Reflection.AssemblyDescription("Campaign aspect ratio and HUD patcher for iw5sp.exe, Steam build 24615914.")]
[assembly: System.Reflection.AssemblyVersion("1.1.0.0")]

internal static partial class Game
{
    // Resolve from this assembly, never from a shortcut's working directory.
    static readonly string Folder = Path.GetDirectoryName(typeof(Game).Assembly.Location);
    static readonly string Target = Path.Combine(Folder, "iw5sp.exe");
    const string SteamBuild = "24615914";
    const string Original = "A97D2BBC7E495E4CF1A3B7E9A021E25B2C7B461D63F2B88D3CFE8782E8DC1023";
    const int Size = 5625400;
    // The aspect selector (x64 function at RVA 0x1BDA40) stores the chosen ratio
    // into [rbx+0x18] of a mode struct. Two branches write 16/9 as an immediate
    // ("mov dword ptr [rbx+0x18], 0x3FE38E39"): the explicit 16:9 setting and the
    // Auto branch (floor(16*height/width+0.5) < 10). Every ultrawide preset lands
    // in the Auto branch, so both immediates must be patched together.
    const int OffsetExplicit = 0x1BCEF3, OffsetAuto = 0x1BCFDC;
    // Two further 16/9 copies live in .rdata: a cvar default table at 0x3F6CC8
    // and a descending ratio table at 0x45C2D0. Leave them untouched, like the
    // MW2 numeric table at 0x3661D0. A global byte replacement would hit both.

    // MW3 single-player settings live in players2, not players. Best effort only:
    // an unreadable or unusual config falls back to the last preset.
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
            throw new IOException("Place the MW3 patcher in the same folder as iw5sp.exe, then reopen it.");
        if ((info.Attributes & FileAttributes.ReparsePoint) != 0)
            throw new IOException("Use the actual game files in this folder. File links are unsupported.");
        if (info.Length != Size)
            throw new IOException("Unexpected file size for " + info.Name + ". Requires Steam build 24615914.");
        return File.ReadAllBytes(file);
    }

    // Only the two renderer immediates. Leave the .rdata tables alone.
    static void SetRatio(byte[] bytes, float ratio)
    {
        byte[] value = BitConverter.GetBytes(ratio);
        Buffer.BlockCopy(value, 0, bytes, OffsetExplicit, 4);
        Buffer.BlockCopy(value, 0, bytes, OffsetAuto, 4);
    }

    // Steam 24615914 only. The wide placement path already checks the active
    // aspect at RVA 0x64FE6C. Use that same value for width / aspect, keeping
    // the original viewport, centering, 4:3 multiplier and Y scale intact.
    // divss xmm1,[rip+disp32] ends at RVA 0x8DB13. Only its operand changes.
    const int HudOperand = 0x8CF0F;
    const int StockDivisor = 0x3F7EC8 - 0x8DB13;
    const int ActiveDivisor = 0x64FE6C - 0x8DB13;
    internal static bool HudActive { get; private set; }

    // The movie function at RVA 0x1A16F0.
    // File offset, original bytes, new bytes.
    static readonly string[] MovieEdits =
    {
        "1A0AFB 8b05776f6e01 8b057b6f6e01", // mov eax, dword ptr [rip + 0x16e6f7b]
        "1A0B35 8b05416f6e01 8b053d6f6e01", // mov eax, dword ptr [rip + 0x16e6f3d]
        "1A0B6D f30f59052b6f6e01 f30f590553672500", // mulss xmm0, dword ptr [rip + 0x256753]
        "1A0B8E f30f5e0532672500 f30f5e050a6f6e01", // divss xmm0, dword ptr [rip + 0x16e6f0a]
        "1A0B75 410f28d2 410f28da", // movaps xmm3, xmm10
        "1A0BC2 410f28d9 410f28d1", // movaps xmm2, xmm9
        "1A0BDC 410f28d9 410f28d1", // movaps xmm2, xmm9
        "1A0BE5 410f28d2 410f28da", // movaps xmm3, xmm10
        "1A0BEE 0f57c0 0f57c9", // xorps xmm1, xmm1
        "1A0BFF 0f28ce 0f28c6", // movaps xmm0, xmm6
        "1A0C1E 410f28db 410f28d3", // movaps xmm2, xmm11
        "1A0C27 410f28d2 410f28da", // movaps xmm3, xmm10
        "1A0C32 410f28c9 410f28c1", // movaps xmm0, xmm9
        "1A0C3B 0f57c0 0f57c9", // xorps xmm1, xmm1
    };

    static int Inspect(out bool hud, out bool movies)
    {
        byte[] bytes = Read(Target);
        float value = BitConverter.ToSingle(bytes, OffsetExplicit);
        int index = Array.FindIndex(Choices, p => p.Ratio == value);
        int operand = BitConverter.ToInt32(bytes, HudOperand);
        hud = operand == ActiveDivisor;
        movies = HasMovies(bytes);
        if (BitConverter.ToSingle(bytes, OffsetAuto) != value ||
            (index < 0 && (value != 16f / 9f || hud || movies)) ||
            (!hud && operand != StockDivisor))
            throw new IOException("Unknown version or incomplete MW3 patch. No changes made.");
        SetRatio(bytes, 16f / 9f);
        BitConverter.GetBytes(StockDivisor).CopyTo(bytes, HudOperand);
        SetMovies(bytes, false);
        if (Hash(bytes) != Original)
            throw new IOException("Unknown version or modification. Only Steam build 24615914 is supported.");
        return index;
    }

    internal static int Detect()
    {
        bool hud, movies;
        int index = Inspect(out hud, out movies);
        HudActive = hud;
        MoviesActive = movies;
        return index;
    }

    internal static void Change(int expected, int selection)
    {
        if (selection < -1 || selection >= Choices.Length)
            throw new ArgumentOutOfRangeException("selection");
        if (Process.GetProcessesByName("iw5sp").Length > 0)
            throw new IOException("Close MW3 before changing the game file.");
        bool wasHud = HudActive, hadMovies = MoviesActive;
        Func<bool> unchanged = delegate {
            bool actual, movies;
            return Inspect(out actual, out movies) == expected && actual == wasHud && movies == hadMovies;
        };
        if (!unchanged()) throw new IOException("The game file changed. Reopen the patcher.");
        if (selection == -1 && expected == -1) return;
        // At the active preset, only toggle HUD correction. A new preset, or a patch from
        // before the movie fix, gets everything.
        bool enableHud = selection >= 0 && (selection != expected || !hadMovies || !wasHud);
        ChangeFromBackup(expected, Original, delegate(byte[] output)
        {
            if (selection < 0) return;
            SetRatio(output, Choices[selection].Ratio);
            SetMovies(output, true);
            if (enableHud) BitConverter.GetBytes(ActiveDivisor).CopyTo(output, HudOperand);
        }, unchanged);
        HudActive = enableHud;
        MoviesActive = selection >= 0;
    }
}
