internal sealed class ThisTitle : ExeTitle
{
    internal ThisTitle()
    {
        Name = "Modern Warfare 3";
        Year = "2011";
        ModFov(65);
    }

    internal override bool Outdated { get { return !Game.MoviesActive || !Game.HudActive || !Game.EdgesActive; } }

    internal override string Message(int current)
    {
        return current < 0 ? "" : Outdated ? OldVersion : "";
    }
}
