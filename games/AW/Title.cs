internal sealed class ThisTitle : ModFovTitle
{
    internal ThisTitle()
    {
        Name = "Advanced Warfare";
        Year = "2014";
        ModFov(65);
    }

    internal override bool ModMode { get { return true; } }
    internal override bool RestoreOnly { get { return Game.RestoreOnly; } }
    internal override bool Outdated { get { return Game.Outdated; } }

    internal override string ExtraText
    {
        get { return !Game.VramApplied ? "Apply fixes for high vram gpus" : Game.VramCanUndo ? "Undo fixes for high vram gpus" : "Fixes for high vram gpus are on"; }
    }
    internal override bool ExtraOn { get { return !Game.VramApplied || Game.VramCanUndo; } }
    internal override string RunExtra()
    {
        bool turnOn = !Game.VramApplied;
        Game.ChangeVram(turnOn);
        return turnOn
            ? "High vram fixes on: video memory scale 0, no sun and spot shadow caching. Your old settings file is saved in players2."
            : "High vram fixes undone. The settings are back to what they were.";
    }

    internal override string Status(int current, out bool good)
    {
        good = current >= 0;
        return good ? "Mod installed" + Gap + "hid.dll" : "Mod not installed" + Gap + "s1_sp64_ship.exe is never changed";
    }

    internal override string RestoreOnlyMessage(int current) { return "The game was updated, so the mod does nothing. Click Remove mod."; }

    int InGame { get { return System.IO.File.Exists(Game.RatioPath) ? FovKept : 0; } }
    internal override int FovSet { get { return InGame != 0 ? InGame : base.FovSet; } }
    internal override void Change(int current, int selection, int fov, bool borderless)
    {
        base.Change(current, selection, fov == 0 && selection >= 0 ? InGame : fov, borderless);
    }

    protected override string Hint { get { return OnAuto; } }
    internal override string Message(int current)
    {
        return current < 0 ? "" : Outdated ? "The installed mod is from an older version. Click Update mod." : "";
    }

    internal override string Done(int selection, bool borderless)
    {
        return selection < 0
            ? "Mod removed. You can delete the COD-Ultrawide-AW logs too."
            : "Mod installed. " + Hint + (Game.Fullscreen == null ? "" : " Fullscreen now uses " + Game.Fullscreen + ".");
    }
}
