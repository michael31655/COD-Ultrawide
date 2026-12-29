[assembly: System.Reflection.AssemblyTitle("Ghosts Ultrawide")]
[assembly: System.Reflection.AssemblyProduct("COD Ultrawide - Ghosts (2013)")]
[assembly: System.Reflection.AssemblyDescription("Campaign patcher for iw6sp64_ship.exe.")]
[assembly: System.Reflection.AssemblyVersion("1.5.0.0")]

internal static partial class Game
{
    const string ProcessName = "iw6sp64_ship";
    const string GameTitle = "Call of Duty: Ghosts";
    static string PatcherName { get { return Title.FileName; } }

#if GHOSTS_TEST
    internal const string GhostsNotice = "Test build for simulated files only. This build cannot patch the game.";
    const string SteamBuild = "testdata";
    const string Original = "89A5F8F72B025DF839BBA9305B3AF0EDAEB02BEF11344A7C4AE15BAABB86195F";
    const int Size = 8192, Offset = 0x908;
#else
    const string SteamBuild = "24723416";
    const string Original = "E9F62F2B780D2DCE8180F4B5FD9F0022E10C9F2596CC8066128C21169B74F110";
    const int Size = 13016568, Offset = 0x6C27C0;

    const ulong StockStack = 755360, WantedStack = 2097152;
    static int StackField(byte[] bytes) { return System.BitConverter.ToInt32(bytes, 60) + 24 + 72; }
    static ulong Stack(byte[] bytes) { return System.BitConverter.ToUInt64(bytes, StackField(bytes)); }
    static void SetStack(byte[] bytes, ulong value) { System.BitConverter.GetBytes(value).CopyTo(bytes, StackField(bytes)); }
    internal static bool StackActive { get; private set; }
    internal static bool StackChanged { get; private set; }

    static void Normalize(byte[] bytes)
    {
        int field = StackField(bytes);
        if (field < 0 || field > 4096) return;
        SetRatio(bytes, 16f / 9f);
        SetStack(bytes, StockStack);
    }
#endif
}
