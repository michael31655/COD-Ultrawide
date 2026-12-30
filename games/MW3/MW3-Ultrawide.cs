using System;
using System.IO;
using System.Security.Cryptography;
using System.Text.RegularExpressions;

[assembly: System.Reflection.AssemblyTitle("Modern Warfare 3 Ultrawide")]
[assembly: System.Reflection.AssemblyProduct("COD Ultrawide - Modern Warfare 3 (2011)")]
[assembly: System.Reflection.AssemblyDescription("Campaign aspect ratio and HUD patcher for iw5sp.exe, Steam build 24615914.")]
[assembly: System.Reflection.AssemblyVersion("0.8.0.0")]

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

    static readonly string[] EdgeEdits =
    {
        "2AFFF7 4885c0744df30f100085d2f30f1145a7488d435c41b904000000490f44c141b908000000f30f1000488d4360490f44c1f30f1145ab41b90c000000f30f1000488d4364490f44c1f30f1145aff30f1000eb120f100d708718000f28c10fc6c0ff0f114da7 4885c07507488d05bd8718000f10000f1145a70fc6c0ffeb4b0f57f60f57ffb80000204466440f6ec0c74424200000f0436a04588944242889442430e911010000f30f107720f30f5e37f30f59351f321300f3410f5cf0e9bd1b1300cccccccccccccccc",
        "2B007A 0f849d000000 0f845f000000",
        "2B00D1 488b93a80000004885d20f84710100000fb64b18410f28d80fb643190f28d748895424400f28ce488d55a7488954243889442430894c2428488bcff3440f114c2420e898b5fdffe935010000488b83a8000000410f28d80fb64b190f28d70fb653180f28ce4889442440488d45a74889442438894c2430488bcf89542428f3440f114c2420e855b5fdffe9f2000000 4883bba8000000000f8473010000488d45a74889442438488b93a800000048895424400fb64b18894c24280fb64b19894c2430f3440f114c24204885d2743966440f7ec181f9004055447c2c66440f7ec83d0000f0437c20488b028b003d776869740f84d7feffff3d6761736d0f84ccfeffffe99e000000410f28d80f28d70f28ce4889f9e855b5fdffe9f2000000",
        "2B01DE 488b83a8000000488d4b680fb65319410f28d8440fb643180f28d748894424400f28ce48894c2438488bcf895424304489442428f3440f114c2420e892b4fdffeb32 488d4368e9fcfeffff3d6875645f0f841e1a13003d616e696d0f84131a13003d6261636b0f85541a130081f900007a440f8c24feffffe9f7191300cccccccccccccc",
        "3E1C10 00000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000 81f900007a447d0681c10000808166440f6ec981c900000080660f6ec9f30f58ce410f28d90f28d74889f9e8709aeaff0f28cef3410f58c8410f28d90f28d74889f9e8599aeaffe9ede4ecff3d6d77325f74ade9e1e4ecff",
    };

    static int Inspect(out bool hud, out bool movies, out bool edges, out int fov)
    {
        byte[] bytes = Read(Target);
        float value = BitConverter.ToSingle(bytes, OffsetExplicit);
        int index = Array.FindIndex(Choices, p => p.Ratio == value);
        int operand = BitConverter.ToInt32(bytes, HudOperand);
        hud = operand == ActiveDivisor;
        movies = HasEdits(bytes, MovieEdits);
        edges = HasEdits(bytes, EdgeEdits);
        fov = ReadFov(bytes);
        if (BitConverter.ToSingle(bytes, OffsetAuto) != value ||
            (index < 0 && (value != 16f / 9f || hud || movies || edges || fov != 0)) ||
            (!hud && operand != StockDivisor))
            throw new IOException("Unknown version or incomplete MW3 patch. No changes made.");
        SetRatio(bytes, 16f / 9f);
        BitConverter.GetBytes(StockDivisor).CopyTo(bytes, HudOperand);
        SetEdits(bytes, MovieEdits, false);
        SetEdits(bytes, EdgeEdits, false);
        SetFov(bytes, 0);
        if (Hash(bytes) != Original)
            throw new IOException("Unknown version or modification. Only Steam build 24615914 is supported.");
        return index;
    }

    internal static int Detect()
    {
        bool hud, movies, edges;
        int fov;
        int index = Inspect(out hud, out movies, out edges, out fov);
        HudActive = hud;
        MoviesActive = movies;
        EdgesActive = edges;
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
        bool wasHud = HudActive, hadMovies = MoviesActive, hadEdges = EdgesActive;
        int hadFov = FovActive;
        Func<bool> unchanged = delegate {
            bool actual, movies, edges;
            int number;
            return Inspect(out actual, out movies, out edges, out number) == expected && actual == wasHud && movies == hadMovies && edges == hadEdges && number == hadFov;
        };
        if (!unchanged()) throw new IOException("The game file changed. Reopen the patcher.");
        if (selection == -1 && expected == -1) return;
        ChangeFromBackup(expected, Original, delegate(byte[] output)
        {
            if (selection < 0) return;
            SetRatio(output, Choices[selection].Ratio);
            SetEdits(output, MovieEdits, true);
            SetEdits(output, EdgeEdits, true);
            SetFov(output, fov);
            BitConverter.GetBytes(ActiveDivisor).CopyTo(output, HudOperand);
        }, unchanged);
        HudActive = MoviesActive = EdgesActive = selection >= 0;
        FovActive = fov;
    }
}
