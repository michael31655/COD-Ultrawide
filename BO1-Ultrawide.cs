// Compile with MW2-Ultrawide.cs and /define:BO1. The shared single-offset
// implementation verifies the full normalized executable before every change.
[assembly: System.Reflection.AssemblyTitle("Black Ops Ultrawide - Experimental")]
[assembly: System.Reflection.AssemblyProduct("COD Ultrawide - Black Ops (2010, Experimental)")]
[assembly: System.Reflection.AssemblyDescription("Steam build 87954, single-player only. File-tested, gameplay unverified.")]
[assembly: System.Reflection.AssemblyVersion("1.0.0.0")]

internal static partial class Game
{
    const string ProcessName = "BlackOps";
    const string GameTitle = "Black Ops";
    const string PatcherName = "BO1-Ultrawide-Experimental.exe";
    const string SteamBuild = "87954";
    const string Original = "5F7E83FA34090B0162C70EF8689452EAEE7F2225E83DF62703E9202EE3209549";
    const int Size = 8101944;
    // Both Auto on ultrawide and explicit wide 16:9 reach the load at
    // file offset 0x2B5D95. It reads the .rdata float at VA 0xB613CC.
    // The 16:10 and standard branches use separate constants.
    const int Offset = 0x7603CC;
}
