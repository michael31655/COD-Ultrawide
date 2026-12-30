internal abstract class ConfigTitle : Title
{
    protected string Files, Program, FovLost;

    internal override bool Attention(int current) { return base.Attention(current) || current >= 0 && (Game.SettingsChanged || Game.FovChangedInGame); }

    internal override bool ModMode { get { return true; } }
    internal override bool RestoreOnly { get { return Game.RestoreOnly; } }
    internal override bool Outdated { get { return Game.Outdated; } }
    internal override bool HasBorderless { get { return true; } }
    internal override bool Borderless { get { return Game.Borderless; } }
    internal override string BorderlessClosed(int selected)
    {
        int[] s = Game.Screen();
        return selected < 0 || Game.Choices[selected].Width == s[0] && Game.Choices[selected].Height == s[1] ? null : "only at this screen's size";
    }
    internal override bool FovOpen { get { return Game.ConfigExists; } }
    internal override string FovClosed { get { return "Start a mission first"; } }
    internal override int FovOwn { get { return FovOpen ? Game.FovFormer : FovStock; } }
    internal override int FovSet { get { return Game.FovRecorded; } }
    internal override int FovNow(bool installed) { return FovOpen ? Game.FovNow : FovStock; }
    internal override string FovDone(int fov) { return fov == FovOwn ? "FOV is back at " + fov + "." : "FOV is set to " + fov + "."; }

    internal override void Change(int current, int selection, int fov, bool borderless)
    {
        Game.Fov = fov == 0 ? Settings.FovKeep : fov == FovOwn && !Game.FovChangedInGame ? Settings.FovOff : fov;
        try { Game.Change(current, selection, borderless); }
        finally { Game.Fov = Settings.FovKeep; }
    }

    internal override string ApplyText(Choice c, out bool on)
    {
        on = c.Current >= -1 && !RestoreOnly && c.Selected >= 0;
        if (c.Current < 0) return "Install mod";
        if (RestoreOnly) return "Installed";
        if (Outdated) return "Update mod";
        if (!c.Same) return "Change preset";
        if (Game.SettingsChanged) return "Set size again";
        if (c.Borderless != Game.Borderless) return c.FovMoved ? "Apply changes" : "Set screen mode";
        if (c.FovMoved) return "Set FOV";
        on = false;
        return "Installed";
    }

    internal override string Status(int current, out bool good)
    {
        good = Game.CheckBackup(current);
        return good ? "Originals saved and verified" + Gap + ".bak" : "Original files are saved as .bak on install";
    }

    internal override string BrokenStatus { get { return "Game files" + Gap + Files; } }
    internal override string RestoreOnlyMessage(int current) { return "A game file is missing or from another version. Click Remove mod."; }

    internal override string Message(int current)
    {
        return current < 0 ? ""
            : Outdated ? "The installed files are from another version, incomplete or damaged. Click Update mod."
            : Game.SettingsChanged ? "The game is set to another size or window mode. To go back, click Set size again."
            : Game.FovChangedInGame ? FovLost
            : "";
    }

    internal override string Done(int selection, bool borderless)
    {
        return selection < 0
            ? "Mod removed. The original files and your former video settings are back."
            : "Mod installed: " + Game.Size(selection) + (borderless ? ", borderless fullscreen." : ", fullscreen.") + (Settings.ScalingInUse() ? " Windows display scaling is now off for " + Program + "." : "") + (Game.ConfigExists ? "" : " The first start restarts the picture once.");
    }
}
