#if GHOSTS_TEST
internal sealed class ThisTitle : Title
{
    internal ThisTitle()
    {
        Name = "Ghosts";
        Year = "2013";
        Suffix = " (simulation only)";
    }

    internal override void Change(int current, int selection, int fov, bool borderless) { Game.Change(current, selection); }
    internal override string Message(int current) { return Game.GhostsNotice; }
    internal override string Done(int selection, bool borderless) { return null; }
}
#else
internal sealed class ThisTitle : ModFovTitle
{
    internal ThisTitle()
    {
        Name = "Ghosts";
        Year = "2013";
        ModFov(65);
    }

    internal override bool Outdated { get { return !Game.MoviesActive || !Game.StackActive; } }
    int InGame { get { return Game.MovieFile ? FovKept : 0; } }
    internal override int FovSet { get { return InGame != 0 ? InGame : base.FovSet; } }
    internal override void Change(int current, int selection, int fov, bool borderless)
    {
        base.Change(current, selection, fov == 0 && selection >= 0 ? InGame : fov, borderless);
    }

    internal override bool RestoreOn(int current) { return current >= 0 || current == -1 && (Game.MovieFile || Game.StackChanged); }

    internal override string Message(int current)
    {
        return current < 0 ? "" : Outdated ? OldVersion : "";
    }
}
#endif
