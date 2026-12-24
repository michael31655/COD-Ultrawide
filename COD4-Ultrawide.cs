// Compile with the shared menu and experimental scanner using /define:COD4.
using System;

[assembly: System.Reflection.AssemblyTitle("Call of Duty 4 Ultrawide - Experimental")]
[assembly: System.Reflection.AssemblyProduct("COD Ultrawide - Modern Warfare (2007, Experimental)")]
[assembly: System.Reflection.AssemblyDescription("Experimental single-player patcher. Steam build 2737681 file-tested. Gameplay unverified.")]
[assembly: System.Reflection.AssemblyVersion("1.0.0.0")]

internal static partial class Game
{
    // No folder search, multiplayer target, or alternate executable names.
    const string GameFile = "iw3sp.exe";
    const string SteamBuild = "2737681";
    const int SteamSize = 3035136, SteamOffset = 0x2C7E14;
    const string SteamHash = "7AEC4E2E3FA9ED188809D09FC08149C9024F6208E2F296149FFD0FC90757A2ED";

    static bool IsCod4(string text)
    {
        return text.IndexOf("iw3sp.exe", StringComparison.OrdinalIgnoreCase) >= 0 ||
               text.IndexOf("Call of Duty 4", StringComparison.OrdinalIgnoreCase) >= 0 ||
               text.IndexOf("Call of Duty(R) 4", StringComparison.OrdinalIgnoreCase) >= 0;
    }

    // A reciprocal lookup table can contain all three ratios without controlling
    // display selection. Reject dense runs even if they are the only match.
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
