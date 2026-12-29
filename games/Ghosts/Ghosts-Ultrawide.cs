[assembly: System.Reflection.AssemblyTitle("Ghosts Ultrawide")]
[assembly: System.Reflection.AssemblyProduct("COD Ultrawide - Ghosts (2013)")]
[assembly: System.Reflection.AssemblyDescription("Campaign patcher for iw6sp64_ship.exe.")]
[assembly: System.Reflection.AssemblyVersion("1.0.0.0")]

internal static partial class Game
{
    const string ProcessName = "iw6sp64_ship";
    const string GameTitle = "Call of Duty: Ghosts";
    const string PatcherName = "Ghosts-Ultrawide-patcher.exe";

#if GHOSTS_TEST
    internal const string GhostsNotice = "Test build for simulated files only. This build cannot patch the game.";
    const string SteamBuild = "testdata";
    const string Original = "89A5F8F72B025DF839BBA9305B3AF0EDAEB02BEF11344A7C4AE15BAABB86195F";
    const int Size = 8192, Offset = 0x908;
#else
    const string SteamBuild = "24723416";
    const string Original = "E9F62F2B780D2DCE8180F4B5FD9F0022E10C9F2596CC8066128C21169B74F110";
    const int Size = 13016568, Offset = 0x6C27C0;
    internal const string GhostsNotice = "Steam build " + SteamBuild +
        ". Applying the patch backs up the campaign EXE and invalidates its signature until restored.";
#endif
}
