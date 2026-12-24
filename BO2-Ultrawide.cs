// Compile together with MW2-Ultrawide.cs and /define:BO2.
[assembly: System.Reflection.AssemblyTitle("Black Ops II Ultrawide - Experimental")]
[assembly: System.Reflection.AssemblyProduct("COD Ultrawide - Black Ops II (2012, Experimental)")]
[assembly: System.Reflection.AssemblyDescription("Steam build 26246181, campaign only. File-tested, gameplay unverified.")]
[assembly: System.Reflection.AssemblyVersion("1.0.0.0")]

internal static partial class Game
{
    const string ProcessName = "t6sp";
    const string GameTitle = "Black Ops II";
    const string PatcherName = "BO2-Ultrawide-Experimental.exe";
    const string SteamBuild = "26246181";
    const string Original = "6ECB35C2EBA856A63F70F2DB110A42F0BCCAF3B87A7A5FFF6AC39628321B9858";
    const int Size = 11127288;
    // Unique 16:9 float in .rdata, immediately followed by 16:10 and 4:3.
    // File layout confirmed. The in-game projection still needs testing.
    const int Offset = 0x724C60;
}
