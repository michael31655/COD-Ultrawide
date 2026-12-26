[assembly: System.Reflection.AssemblyTitle("MW2 Ultrawide")]
[assembly: System.Reflection.AssemblyProduct("COD Ultrawide - Modern Warfare 2 (2009)")]
[assembly: System.Reflection.AssemblyDescription("Campaign patcher for iw4sp.exe, Steam build 25374375.")]
[assembly: System.Reflection.AssemblyVersion("1.1.0.0")]

internal static partial class Game
{
    const string ProcessName = "iw4sp";
    const string GameTitle = "MW2";
    const string PatcherName = "MW2-Ultrawide-patcher.exe";
    const string SteamBuild = "25374375";
    const string Original = "2F8C9CFDA1B8C0FB308FD9719577154E8222FC7654F5E8F1BF54579BCA69D805";
    const int Size = 4480056, Offset = 0x384088;

    // The movie function at RVA 0xB830. It divided by the same number the ratio patch
    // changes, so it now uses the untouched 16:9 value at RVA 0x367BD0.
    // File offset, original bytes, new bytes.
    static readonly string[] MovieEdits =
    {
        "AC67 8b05bb7e1004 8b05bf7e1004", // mov eax, dword ptr [rip + 0x4107ebf]
        "AC8C 8b059a7e1004 8b05967e1004", // mov eax, dword ptr [rip + 0x4107e96]
        "ACA9 f30f59058f7e1004 f30f59051fc33500", // mulss xmm0, dword ptr [rip + 0x35c31f]
        "ACBC f30f5e05c4a13700 f30f5e057c7e1004", // divss xmm0, dword ptr [rip + 0x4107e7c]
        "AD66 f3440f114218 f3440f11421c", // movss dword ptr [rdx + 0x1c], xmm8
        "AD6C f30f11721c f30f117218", // movss dword ptr [rdx + 0x18], xmm6
        "AE2E f30f117a14 f30f117a10", // movss dword ptr [rdx + 0x10], xmm7
        "AE33 f3440f114218 f3440f11421c", // movss dword ptr [rdx + 0x1c], xmm8
        "AE39 f30f11721c f30f117218", // movss dword ptr [rdx + 0x18], xmm6
        "AE3E 897a10 897a14", // mov dword ptr [rdx + 0x14], edi
        "AF0E f30f117214 f30f117210", // movss dword ptr [rdx + 0x10], xmm6
        "AF13 f3440f114218 f3440f11421c", // movss dword ptr [rdx + 0x1c], xmm8
        "AF19 f3440f114a1c f3440f114a18", // movss dword ptr [rdx + 0x18], xmm9
        "AF1F 897a10 897a14", // mov dword ptr [rdx + 0x14], edi
    };
}
