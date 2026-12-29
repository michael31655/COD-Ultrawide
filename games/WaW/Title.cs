internal sealed class ThisTitle : ModFovTitle
{
    internal ThisTitle()
    {
        Name = "World at War";
        Year = "2008";
        ModFov(65);
    }

    internal override bool ModMode { get { return Game.SteamMode; } }
    internal override bool OldPatch { get { return Game.OldPatch; } }
    internal override bool RestoreOnly { get { return Game.RestoreOnly; } }
    internal override bool Outdated { get { return Game.Outdated; } }
    internal override bool FovOpen { get { return Game.SteamMode; } }
    internal override string FovClosed { get { return "Steam version only"; } }

    internal override string Status(int current, out bool good)
    {
        if (!ModMode || OldPatch) return base.Status(current, out good);
        Game.CheckBackup(-1);
        good = current >= 0;
        return good ? "Mod installed" + Gap + "faultrep.dll" : "Mod not installed" + Gap + "CoDWaW.exe is never changed";
    }

    internal override string BrokenStatus { get { return ModMode && !OldPatch ? "Mod file" + Gap + "faultrep.dll" : "Expected backup" + Gap + Game.BackupName; } }

    internal override string RestoreOnlyMessage(int current)
    {
        return current >= 0
            ? "This file is unverified. Only Restore original is available. Keep the backup in this folder."
            : "This file is unverified, so patching is turned off. It matches the saved backup.";
    }

    internal override bool Attention(int current) { return base.Attention(current) || current < 0 && Game.ProfileMessage != ""; }
    internal override string Message(int current)
    {
        return current < 0 ? Game.ProfileMessage
            : OldPatch ? "An older patch stops the game from starting. Click Install mod to fix it."
            : !ModMode ? ""
            : Outdated ? "The installed mod is from an older version. Click Update mod." : "";
    }

    internal override string Done(int selection, bool borderless)
    {
        return !ModMode ? base.Done(selection, borderless) : selection < 0 ? "Mod removed. The game is back to its original 16:9." : "Mod installed. " + Hint;
    }
}
