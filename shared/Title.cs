using System;
using System.IO;

internal sealed class Choice
{
    internal int Current, Selected;
    internal bool FovMoved, Borderless;
    internal bool Same { get { return Current >= 0 && Selected == Current; } }
}

internal abstract class Title
{
    internal const string Gap = "    /    ";
#if FOV
    internal static readonly bool FovReady = true;
#else
    internal static readonly bool FovReady = false;
#endif
    internal const int FovLow = 65, FovHigh = 105;

    internal static string FileName { get { return Path.GetFileName(typeof(Title).Assembly.Location); } }
    internal string Name, Year, Suffix = "";
    internal string Window { get { return Name + " Ultrawide" + Suffix; } }
    internal int FovStock;
    internal bool HasFov { get { return FovStock != 0; } }

    protected void ModFov(int stock)
    {
        if (!FovReady) return;
        FovStock = stock;
    }

    internal virtual bool ModMode { get { return false; } }
    internal virtual bool OldPatch { get { return false; } }
    internal virtual bool RestoreOnly { get { return false; } }
    internal virtual bool Outdated { get { return false; } }
    internal virtual bool ChecksResult { get { return false; } }

    internal virtual bool FovOpen { get { return true; } }
    internal virtual string FovClosed { get { return ""; } }
    internal virtual int FovOwn { get { return FovStock; } }
    internal virtual int FovSet { get { return 0; } }
    internal virtual int FovNow(bool installed) { return installed && FovSet != 0 ? FovSet : FovStock; }

    string KeptFile { get { return Path.Combine(Path.GetDirectoryName(typeof(Title).Assembly.Location), "COD-Ultrawide-FOV-" + Year + ".txt"); } }

    internal int FovKept
    {
        get
        {
            int number;
            try { return FovOpen && File.Exists(KeptFile) && int.TryParse(File.ReadAllText(KeptFile), out number) && number >= FovLow && number <= FovHigh ? number : 0; }
            catch (IOException) { return 0; }
            catch (UnauthorizedAccessException) { return 0; }
        }
    }

    internal void KeepFov(int number)
    {
        try { if (number == 0) File.Delete(KeptFile); else File.WriteAllText(KeptFile, number.ToString()); }
        catch (IOException) { }
        catch (UnauthorizedAccessException) { }
    }

    internal virtual string FovDone(int fov) { return fov == FovStock ? "FOV is back at the game's " + fov + "." : "FOV is set to " + fov + "."; }

#if BORDERLESS
    internal virtual bool HasBorderless { get { return true; } }
    internal virtual bool Borderless { get { return WindowMode.On; } }
    internal virtual string BorderlessClosed(int selected) { return !FovOpen ? FovClosed : WindowMode.Ready ? null : "start the game once first"; }
    internal virtual void CheckBorderless() { WindowMode.Check(); }
    internal virtual string SetBorderless(bool on)
    {
        bool scaled = WindowMode.Set(on);
        return on ? "Borderless fullscreen is on." + (scaled ? Scaling.Done : "") : "Borderless fullscreen is off.";
    }
    internal virtual bool BorderlessLeft { get { return WindowMode.Left; } }
    internal virtual void UndoBorderless() { WindowMode.Undo(); }
#else
    internal virtual bool HasBorderless { get { return false; } }
    internal virtual bool Borderless { get { return false; } }
    internal virtual string BorderlessClosed(int selected) { return null; }
    internal virtual void CheckBorderless() { }
    internal virtual string SetBorderless(bool on) { return null; }
    internal virtual bool BorderlessLeft { get { return false; } }
    internal virtual void UndoBorderless() { }
#endif

    internal virtual string ExtraText { get { return null; } }
    internal virtual bool ExtraOn { get { return false; } }
    internal virtual string RunExtra() { return null; }

    protected const string OnAuto = "Keep the in-game aspect ratio on Auto.";
    protected const string OnWide = "Use your native resolution, with the aspect ratio on Auto or Wide 16:9.";
    protected const string OldVersion = "This patch is from an older version. Click Update patch.";

    internal virtual bool Attention(int current) { return RestoreOnly || OldPatch || current >= 0 && Outdated; }
    internal abstract string Message(int current);
    internal virtual string RestoreOnlyMessage(int current) { return ""; }
    internal abstract string Done(int selection, bool borderless);
    internal abstract void Change(int current, int selection, int fov, bool borderless);

    internal virtual string Status(int current, out bool good)
    {
        good = Game.CheckBackup(current);
        return (good ? "Backup verified" : "Auto backup on apply") + Gap + Game.BackupName;
    }

    internal virtual string BrokenStatus { get { return (ModMode ? "Mod file" : "Expected backup") + Gap + Game.BackupName; } }

    internal virtual string ApplyText(Choice c, out bool on)
    {
        bool open = c.Current >= -1 && !RestoreOnly && c.Selected >= 0;
        on = open;
        if (c.Current < 0 || (ModMode && OldPatch)) return ModMode ? "Install mod" : "Apply patch";
        if (!c.Same) return ModMode ? "Change ratio" : "Apply patch";
        if (Outdated && open) return ModMode ? "Update mod" : "Update patch";
        bool mode = HasBorderless && c.Borderless != Borderless;
        if (open && (c.FovMoved || mode)) return c.FovMoved && mode ? "Apply changes" : mode ? "Set screen mode" : "Set FOV";
        on = false;
        return ModMode ? "Installed" : "Already applied";
    }

    internal virtual string RestoreText { get { return ModMode && !OldPatch ? "Remove mod" : "Restore original"; } }
    internal virtual bool RestoreOn(int current) { return current >= 0; }
}
