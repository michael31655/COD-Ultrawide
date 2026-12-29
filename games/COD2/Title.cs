internal sealed class ThisTitle : Title
{
    internal ThisTitle()
    {
        Name = "Call of Duty 2";
        Year = "2005";
        ModFov(Game.FovGame);
    }

    internal override bool Outdated { get { return Game.Outdated; } }
    internal override bool RestoreOn(int current) { return current >= 0 || current == -1 && Game.HasRecord; }
    internal override int FovSet { get { return Game.FovInstalled; } }

    internal override void Change(int current, int selection, int fov, bool borderless)
    {
        Game.Fov = fov == 0 ? Game.FovKeep : fov == FovStock && Game.FovInstalled == Game.FovOff ? Game.FovOff : fov;
        try { Game.Change(current, selection); }
        finally { Game.Fov = Game.FovKeep; }
    }

    internal override string ApplyText(Choice c, out bool on)
    {
        string text = base.ApplyText(c, out on), todo = c.Same ? Game.SettingsToDo(c.Current) : "";
        if (!c.Same || Outdated || todo == "") return text;
        on = true;
        return todo;
    }

    internal override bool Attention(int current) { return base.Attention(current) || current >= 0 && Game.SettingsToDo(current) != ""; }

    internal override string Message(int current)
    {
        if (current < 0) return "";
        string todo = Game.SettingsToDo(current);
        return Outdated || todo == "Update patch" ? "An older version is installed. Click Update patch."
            : todo != "" ? "The game's settings differ from this size. Click Set resolution."
            : "";
    }

    internal override string Done(int selection, bool borderless) { return Game.Report; }
}
