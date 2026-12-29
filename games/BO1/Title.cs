internal sealed class ThisTitle : ModFovTitle
{
    internal ThisTitle()
    {
        Name = "Black Ops";
        Year = "2010";
        ModFov(65);
    }

    internal override bool ModMode { get { return true; } }
    internal override bool OldPatch { get { return Game.OldPatch; } }
    internal override bool RestoreOnly { get { return Game.RestoreOnly; } }
    internal override bool Outdated { get { return Game.Outdated; } }
    internal override bool ChecksResult { get { return true; } }

    internal override string Status(int current, out bool good)
    {
        good = current >= 0 && !OldPatch;
        return good ? "Mod installed" + Gap + "XINPUT1_3.dll"
            : OldPatch ? "BlackOps.exe has an older patch" : "Mod not installed" + Gap + "BlackOps.exe is original";
    }

    internal override string RestoreOnlyMessage(int current) { return "This BlackOps.exe is not the version the mod was made for. Click Remove mod."; }

    protected override string Hint { get { return OnAuto; } }
    internal override string Message(int current)
    {
        return current < 0 ? ""
            : OldPatch ? "BlackOps.exe has an older patch. Click Install mod to restore it and switch to the mod."
            : Outdated ? "The mod file is damaged or from another version. Click Update mod." : "";
    }

    internal override string Done(int selection, bool borderless)
    {
        return selection < 0
            ? "Mod removed. BlackOps.exe is original. You can delete COD-Ultrawide-BO1.log too."
            : "Mod installed. " + Hint;
    }
}
