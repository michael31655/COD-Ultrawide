// TEST BUILD, not released. Edits two stored numbers in gfx_d3d_x86_s.dll, the campaign renderer of
// Call of Duty 2 (2005). CoD2SP_s.exe and the multiplayer files are never opened for writing.
// Compile with build.ps1 in this folder, together with shared/Backup.cs.
using System;
using System.Diagnostics;
using System.IO;
using System.Security.Cryptography;

[assembly: System.Reflection.AssemblyTitle("Call of Duty 2 Ultrawide - test")]
[assembly: System.Reflection.AssemblyProduct("COD Ultrawide - Call of Duty 2 (2005, test build)")]
[assembly: System.Reflection.AssemblyDescription("Test build for Steam build 76657, campaign only. Not yet checked in game.")]
[assembly: System.Reflection.AssemblyVersion("0.1.0.0")]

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
    // atan(tan(40 degrees) * ratio / (16/9)), in the order of Game.Choices.
    const int DetailOffset = 0x19BF90;
    const long StockDetail = 0x3FE6571860000000L;
    static readonly long[] Detail = {
        0x3FEAECD22C1CAAA8L, // 2560 x 1080
        0x3FEB0C7B95A7F760L, // 3440 x 1440
        0x3FEB1F592C24E3D6L, // 3840 x 1600
        0x3FEF8D157F78E48BL, // 3840 x 1200
        0x3FF088DD452D0A97L, // 3840 x 1080
    };

    internal static int Preferred() { return Choices.Length - 1; }

    static string Hash(byte[] bytes)
    {
        using (SHA256 sha = SHA256.Create())
            return BitConverter.ToString(sha.ComputeHash(bytes)).Replace("-", "");
    }

    static byte[] Read(string file)
    {
        FileInfo info = new FileInfo(file);
        if (!info.Exists)
            throw new IOException("Place COD2-test-installer.exe in the Call of Duty 2 folder, beside " + GameFile + ", then reopen it.");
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

    // -1 is the original, otherwise the preset. Every byte is accounted for or the file is refused.
    internal static int Detect()
    {
        byte[] bytes = Read(Target);
        if (Hash(bytes) == Original) return -1;
        float ratio = BitConverter.ToSingle(bytes, AspectOffset);
        long detail = BitConverter.ToInt64(bytes, DetailOffset);
        int index = Array.FindIndex(Choices, p => p.Ratio == ratio);
        Set(bytes, 16f / 9f, StockDetail);
        if (index < 0 || Detail[index] != detail || Hash(bytes) != Original)
            throw new IOException("Unknown version or modification of " + GameFile + ". Only Steam build " + SteamBuild + " is supported.");
        return index;
    }

    internal static void Change(int expected, int selection)
    {
        if (selection < -1 || selection >= Choices.Length) throw new ArgumentOutOfRangeException("selection");
        if (Process.GetProcessesByName("CoD2SP_s").Length != 0)
            throw new IOException("Close Call of Duty 2 before making changes.");
        if (Detect() != expected) throw new IOException("The game file changed. Reopen the installer.");
        if (selection == expected) return;
        try
        {
            ChangeFromBackup(expected, Original, delegate(byte[] output)
            {
                if (selection >= 0) Set(output, Choices[selection].Ratio, Detail[selection]);
            }, delegate { return Detect() == expected; });
        }
        catch (UnauthorizedAccessException) { throw Blocked(); }
        catch (IOException ex)
        {
            int code = System.Runtime.InteropServices.Marshal.GetHRForException(ex) & 0xFFFF;
            if (code == 32 || code == 33 || code == 1175) throw Blocked(); // in use, locked, or cannot be replaced
            throw;
        }
    }

    static IOException Blocked()
    {
        return new IOException("Windows would not change " + GameFile +
            ". It may be in use or read-only, or this folder may not allow changes. Close the game, then try again.");
    }
}
