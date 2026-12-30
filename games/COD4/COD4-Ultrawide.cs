using System;

[assembly: System.Reflection.AssemblyTitle("Call of Duty 4 Ultrawide")]
[assembly: System.Reflection.AssemblyProduct("COD Ultrawide - Modern Warfare (2007)")]
[assembly: System.Reflection.AssemblyDescription("Single-player campaign patcher for iw3sp.exe. File-tested on Steam build 2737681.")]
[assembly: System.Reflection.AssemblyVersion("0.5.1.0")]

internal static partial class Game
{
    const string GameFile = "iw3sp.exe";
    const string SteamBuild = "2737681";
    const int SteamSize = 3035136, SteamOffset = 0x2C7E14;
    const string SteamHash = "7AEC4E2E3FA9ED188809D09FC08149C9024F6208E2F296149FFD0FC90757A2ED";

    static int HeaderFlags(byte[] bytes) { return BitConverter.ToInt32(bytes, 60) + 22; }
    static bool HasMemory(byte[] bytes) { return (bytes[HeaderFlags(bytes)] & 0x20) != 0; }
    static void SetMemory(byte[] bytes, bool wanted)
    {
        if (wanted) bytes[HeaderFlags(bytes)] |= 0x20; else bytes[HeaderFlags(bytes)] &= 0xDF;
    }

    static bool IsCod4(string text)
    {
        return text.IndexOf("iw3sp.exe", StringComparison.OrdinalIgnoreCase) >= 0 ||
               text.IndexOf("Call of Duty 4", StringComparison.OrdinalIgnoreCase) >= 0 ||
               text.IndexOf("Call of Duty(R) 4", StringComparison.OrdinalIgnoreCase) >= 0;
    }

    static bool IsRatioTable(byte[] bytes, int start, int end, int offset)
    {
        if (offset < start + 12 || offset + 16 > end) return false;
        float previous = BitConverter.ToSingle(bytes, offset - 12);
        int direction = 0;
        for (int i = offset - 8; i <= offset + 12; i += 4)
        {
            float next = BitConverter.ToSingle(bytes, i);
            float delta = next - previous;
            if (!(Math.Abs(delta) > 0 && Math.Abs(delta) < 0.03f)) return false;
            if (direction != 0 && Math.Sign(delta) != direction) return false;
            direction = Math.Sign(delta);
            previous = next;
        }
        return true;
    }
}
