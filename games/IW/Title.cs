internal sealed class ThisTitle : Title
{
    internal ThisTitle()
    {
        Name = "Infinite Warfare";
        Year = "2016";
    }

    internal override bool ModMode { get { return true; } }
    internal override bool RestoreOnly { get { return Game.RestoreOnly; } }
    internal override bool Outdated { get { return Game.Outdated; } }
    internal override bool ChecksResult { get { return true; } }

    internal override void Change(int current, int selection, int fov, bool borderless) { Game.Change(current, selection); }

    internal override string Status(int current, out bool good)
    {
        good = current >= 0;
        return good ? "Mod installed" + Gap + "dsound.dll" : "Mod not installed" + Gap + "iw7_ship.exe is never changed";
    }

    internal override string RestoreOnlyMessage(int current) { return "iw7_ship.exe is missing or not the version the mod was made for. Click Remove mod."; }

    internal override string Message(int current)
    {
        return current >= 0 && Outdated ? "The mod file is damaged or from another version. Click Update mod." : "";
    }

    internal override string Done(int selection, bool borderless)
    {
        return selection < 0 ? "Mod removed. You can delete COD-Ultrawide-IW.log too." : "Mod installed.";
    }
}
