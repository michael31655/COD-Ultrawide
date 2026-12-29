internal abstract class ExeTitle : Title
{
    protected virtual string Hint { get { return OnWide; } }

    internal override int FovSet { get { return Game.FovActive; } }
    internal override string FovDone(int fov) { return base.FovDone(fov) + " It counts from the next mission. Saved games keep theirs."; }

    internal override void Change(int current, int selection, int fov, bool borderless)
    {
        if (fov == 0) Game.Change(current, selection);
        else Game.ChangeWithFov(current, selection, fov == FovStock ? 0 : fov);
    }

    internal override string Done(int selection, bool borderless)
    {
        return selection < 0
            ? "Original restored. The backup stays in this folder."
            : "Patch installed. " + Hint;
    }
}
