internal sealed class ThisTitle : Title
{
    internal ThisTitle()
    {
        Name = "Black Ops II";
        Year = "2012";
    }

    internal override bool ModMode { get { return true; } }
    internal override bool OldPatch { get { return Game.OldPatch; } }
    internal override bool RestoreOnly { get { return Game.RestoreOnly; } }
    internal override bool Outdated { get { return Game.Outdated; } }
    internal override bool ChecksResult { get { return true; } }

    internal override void Change(int current, int selection, int fov, bool borderless) { Game.Change(current, selection); }

    internal override string Status(int current, out bool good)
    {
        good = current >= 0 && !OldPatch;
        return good ? "Mod installed" + Gap + "faultrep.dll"
            : OldPatch ? "t6sp.exe has an older patch" : "Mod not installed" + Gap + "t6sp.exe is original";
    }

    internal override string RestoreOnlyMessage(int current) { return "t6sp.exe is missing or not the version the mod was made for. Click Remove mod."; }

    internal override string Message(int current)
    {
        return current < 0 ? ""
            : OldPatch ? "t6sp.exe has an older patch. Click Install mod to restore it and switch to the mod."
            : Outdated ? "The mod file is damaged or from another version. Click Update mod." : "";
    }

    internal override string Done(int selection, bool borderless)
    {
        return selection >= 0 ? "Mod installed. " + OnAuto
            : Game.ExeRestored ? "Mod removed. Original t6sp.exe restored and verified."
            : "Mod removed. You can delete COD-Ultrawide-BO2.log too.";
    }
}
