// TEST BUILD 3, confirmed in game in short tests at 5120 x 1440. Changes gfx_d3d_x86_s.dll, the campaign renderer of Call of Duty 2 (2005),
// and a few lines in the campaign's own config.cfg. CoD2SP_s.exe and multiplayer are never written.
// Compile with build.ps1 in this folder, together with shared/Backup.cs. Config handling is in Settings.cs.
using System;
using System.Diagnostics;
using System.IO;
using System.Security.Cryptography;

[assembly: System.Reflection.AssemblyTitle("Call of Duty 2 Ultrawide - test build 3")]
[assembly: System.Reflection.AssemblyProduct("COD Ultrawide - Call of Duty 2 (2005, test build)")]
[assembly: System.Reflection.AssemblyDescription("Test build 3 for Steam build 76657, campaign only.")]
[assembly: System.Reflection.AssemblyVersion("0.3.0.0")]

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
        0x3FF088DD452D0A97L  // 3840 x 1080
    };
    // On a video restart the game unloads this DLL and loads it again while the renderer's second thread
    // is still waiting inside it. That only works if the DLL returns to the same address. Its preferred
    // address, 0x10000000, is normally taken by the game's own memory, so Windows picks a new one each time
    // and the thread wakes up in unmapped memory. 0x40000000 is normally free, both times.
    const int BaseOffset = 0x154, RelocOffset = 0x1AC000, RelocSize = 0x13694;
    const uint StockBase = 0x10000000, FreeBase = 0x40000000;

    // Files from test build 1 have the numbers but not the new address.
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

    // -1 is the original, otherwise the preset. Every byte is accounted for or the file is refused.
    internal static int Detect()
    {
        Outdated = false;
        byte[] bytes = Read(Target);
        if (Hash(bytes) == Original) return -1;
        float ratio = BitConverter.ToSingle(bytes, AspectOffset);
        long detail = BitConverter.ToInt64(bytes, DetailOffset);
        int index = Array.FindIndex(Choices, p => p.Ratio == ratio);
        uint address = BitConverter.ToUInt32(bytes, BaseOffset);
        Set(bytes, 16f / 9f, StockDetail);
        if (index < 0 || Detail[index] != detail || (address != StockBase && address != FreeBase) ||
            !Rebase(bytes, StockBase) || Hash(bytes) != Original)
            throw new IOException("Unknown version or modification of " + GameFile + ". Only Steam build " + SteamBuild + " is supported.");
        Outdated = address == StockBase;
        return index;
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
                    Set(output, Choices[selection].Ratio, Detail[selection]);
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
