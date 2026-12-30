internal sealed class ThisTitle : ExeTitle
{
    internal ThisTitle()
    {
        Name = "Modern Warfare 2";
        Year = "2009";
        ModFov(65);
    }

    internal override bool Outdated { get { return !Game.MoviesActive || !Game.EdgesActive; } }

    protected override string Hint { get { return OnAuto; } }
    internal override string Message(int current)
    {
        return current < 0 ? "" : Outdated ? OldVersion : "";
    }
}
