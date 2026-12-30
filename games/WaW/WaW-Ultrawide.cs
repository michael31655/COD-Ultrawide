[assembly: System.Reflection.AssemblyTitle("World at War Ultrawide")]
[assembly: System.Reflection.AssemblyProduct("COD Ultrawide - World at War (2008)")]
[assembly: System.Reflection.AssemblyDescription("Single-player patcher. Steam build 252004. CoDWaW.exe stays original.")]
[assembly: System.Reflection.AssemblyVersion("0.6.0.0")]

internal static partial class Game
{
    const string GameFile = "CoDWaW.exe";
    const string SteamBuild = "252004";
    const int SteamSize = 5902336, SteamOffset = 0x4AFAC0;
    const string SteamHash = "732900D158982C33E3121F0B86D22230BE79839BBCBFE3BDFC1238F408A7D64D";
}
