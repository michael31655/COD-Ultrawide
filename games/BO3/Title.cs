internal sealed class ThisTitle : Title
{
#if PRIVATETEST
    const string Install = "Install test", Update = "Install test";
#else
    const string Install = "Install mod", Update = "Update mod";
#endif

    internal ThisTitle()
    {
        Name = "Black Ops III";
        Year = "2015";
#if PRIVATETEST
        Suffix = " - Private test";
#endif
    }

    internal override bool ModMode { get { return true; } }
    internal override bool RestoreOnly { get { return Game.RestoreOnly; } }
    internal override bool Outdated { get { return Game.Outdated; } }
    internal override bool ChecksResult { get { return true; } }

    internal override void Change(int current, int selection, int fov, bool borderless) { Game.Change(current, selection); }

    internal override string Status(int current, out bool good)
    {
        good = current >= 0;
        return good ? "Mod installed" + Gap + "d3d11.dll" : "Mod not installed" + Gap + "BlackOps3.exe is never changed";
    }

    internal override string ApplyText(Choice c, out bool on)
    {
        bool installed = c.Current >= 0;
        on = c.Current >= -1 && !RestoreOnly && (!installed || Outdated || Game.ViewLow || c.Borderless != Borderless);
        return !installed ? Install : !on ? "Installed" : Outdated ? Update : Game.ViewLow ? "Set view to 120" : "Set screen mode";
    }

    internal override string RestoreOnlyMessage(int current) { return "BlackOps3.exe is not in this folder. Only Remove mod is available."; }

    internal override bool Attention(int current) { return base.Attention(current) || current >= 0 && (Game.ViewLow || Game.View == null); }
    internal override string Message(int current)
    {
        return current < 0 ? ""
            : Outdated ? "The installed copy is from another build or is damaged. Click " + Update + "."
            : Game.ViewLow ? "Field of View is " + Game.View + " in the game, so objects can be missing near the sides. Click Set view to 120."
            : Game.View != null ? ""
            : Game.FirstStart ? "Field of View is not set yet. Start the game once, close it and reopen this installer."
            : "Set Field of View to 120 in the game.";
    }

    internal override string Done(int selection, bool borderless) { return Game.Note; }
}
