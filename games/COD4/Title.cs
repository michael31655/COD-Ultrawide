internal sealed class ThisTitle : ModFovTitle
{
    internal ThisTitle()
    {
        Name = "Call of Duty 4";
        Year = "2007";
        ModFov(65);
    }

    internal override bool RestoreOnly { get { return Game.RestoreOnly; } }
    internal override bool Outdated { get { return !Game.MoviesActive; } }
    internal override bool RestoreOn(int current) { return current >= 0 || current == -1 && Game.MovieFile; }
    internal override bool FovOpen { get { return Game.IsSteam; } }
    internal override string FovClosed { get { return "Steam version only"; } }

    internal override string RestoreOnlyMessage(int current)
    {
        return current >= 0
            ? "This file is unverified. Only Restore original is available. Keep the backup in this folder."
            : "This file is unverified, so patching is turned off. It matches the saved backup.";
    }

    internal override bool Attention(int current) { return base.Attention(current) || current < 0 && Game.ProfileMessage != ""; }
    internal override string Message(int current)
    {
        return current < 0 ? Game.ProfileMessage : Outdated ? OldVersion : "";
    }
}
