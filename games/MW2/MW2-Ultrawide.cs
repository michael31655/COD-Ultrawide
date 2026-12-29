[assembly: System.Reflection.AssemblyTitle("Modern Warfare 2 Ultrawide")]
[assembly: System.Reflection.AssemblyProduct("COD Ultrawide - Modern Warfare 2 (2009)")]
[assembly: System.Reflection.AssemblyDescription("Campaign patcher for iw4sp.exe, Steam build 25374375.")]
[assembly: System.Reflection.AssemblyVersion("1.1.0.0")]

internal static partial class Game
{
    const string ProcessName = "iw4sp";
    const string GameTitle = "MW2";
    static string PatcherName { get { return Title.FileName; } }
    const string SteamBuild = "25374375";
    const string Original = "2F8C9CFDA1B8C0FB308FD9719577154E8222FC7654F5E8F1BF54579BCA69D805";
    const int Size = 4480056, Offset = 0x384088;

    static readonly string[] MovieEdits =
    {
        "AC67 8b05bb7e1004 8b05bf7e1004",
        "AC8C 8b059a7e1004 8b05967e1004",
        "ACA9 f30f59058f7e1004 f30f59051fc33500",
        "ACBC f30f5e05c4a13700 f30f5e057c7e1004",
        "AD66 f3440f114218 f3440f11421c",
        "AD6C f30f11721c f30f117218",
        "AE2E f30f117a14 f30f117a10",
        "AE33 f3440f114218 f3440f11421c",
        "AE39 f30f11721c f30f117218",
        "AE3E 897a10 897a14",
        "AF0E f30f117214 f30f117210",
        "AF13 f3440f114218 f3440f11421c",
        "AF19 f3440f114a1c f3440f114a18",
        "AF1F 897a10 897a14",
    };
}
