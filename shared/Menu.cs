using System;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.IO;
using System.Windows.Forms;

internal sealed class Preset
{
    public readonly string Family, Modes;
    public readonly float Ratio;
    public Preset(string family, int width, int height, string extra = "")
    {
        Family = family;
        Modes = width + " x " + height + extra;
        Ratio = (float)width / height;
    }
    public override string ToString() { return Family + "     |     " + Modes; }
}

internal static partial class Game
{
    internal static readonly Preset[] Choices = {
        new Preset("21:9", 2560, 1080, "    /    5120 x 2160"),
        new Preset("21:9", 3440, 1440),
        new Preset("24:10", 3840, 1600),
        new Preset("32:10", 3840, 1200, "    /    5120 x 1600"),
        new Preset("32:9", 3840, 1080, "    /    5120 x 1440    /    7680 x 2160")
    };
}

internal sealed class MenuWindow : Form
{
    static readonly Color Lime = Color.FromArgb(191, 233, 105);
    static readonly Color Muted = Color.FromArgb(177, 190, 189);
    static readonly Color Ink = Color.FromArgb(20, 25, 27);
    static readonly Color Slate = Color.FromArgb(36, 44, 46);
    readonly ComboBox list = new ComboBox();
    readonly Panel preview = new Panel();
    readonly Label state, message, backupStatus;
    readonly Button apply, restore;
    int current = -2;

    sealed class MenuButton : Button
    {
        protected override void OnPaint(PaintEventArgs e)
        {
            if (Enabled) { base.OnPaint(e); return; }
            e.Graphics.Clear(Slate);
            TextRenderer.DrawText(e.Graphics, Text, Font, ClientRectangle,
                Color.FromArgb(157, 170, 171), TextFormatFlags.HorizontalCenter | TextFormatFlags.VerticalCenter);
        }
    }

    Label Caption(string text, int x, int y, int w, int h, float size, Color color, bool bold = false)
    {
        Label l = new Label { Text = text, ForeColor = color, BackColor = Color.Transparent,
            Font = new Font("Segoe UI", size, bold ? FontStyle.Bold : FontStyle.Regular, GraphicsUnit.Pixel),
            TextAlign = ContentAlignment.MiddleLeft };
        l.SetBounds(x, y, w, h);
        Controls.Add(l);
        return l;
    }

    Button ActionButton(string name, int x, bool primary)
    {
        Button button = new MenuButton { Text = name, FlatStyle = FlatStyle.Flat,
            BackColor = primary ? Lime : Slate, ForeColor = primary ? Ink : Color.White,
            Font = new Font("Segoe UI", 15, FontStyle.Bold, GraphicsUnit.Pixel),
            Cursor = Cursors.Hand, UseVisualStyleBackColor = false };
        button.FlatAppearance.BorderSize = 0;
        button.SetBounds(x, 416, 236, 44);
        Controls.Add(button);
        return button;
    }

    internal MenuWindow()
    {
#if GHOSTS_TEST
        Text = "Ghosts Ultrawide (simulation only)";
#elif GHOSTS
        Text = "Ghosts Ultrawide";
#elif BO2
        Text = "Black Ops II Ultrawide - Experimental";
#elif BO1
        Text = "Black Ops Ultrawide";
#elif COD4
        Text = "Call of Duty 4 Ultrawide";
#elif WAW
        Text = "World at War Ultrawide - Experimental";
#elif AW
        Text = "Advanced Warfare Ultrawide";
#elif MW3
        Text = "MW3 Ultrawide";
#else
        Text = "MW2 Ultrawide";
#endif
        StartPosition = FormStartPosition.CenterScreen;
        FormBorderStyle = FormBorderStyle.FixedSingle;
        MaximizeBox = false;
        ShowIcon = false;
        BackColor = Ink;
        AutoScaleDimensions = new SizeF(96, 96);
        AutoScaleMode = AutoScaleMode.Dpi;
        ClientSize = new Size(540, 483);
#if GHOSTS
        Caption("GHOSTS   /   2013     \u2022     CAMPAIGN", 24, 18, 490, 21, 12, Lime, true);
#elif BO2
        Caption("BLACK OPS II   /   2012     \u2022     CAMPAIGN     \u2022     EXPERIMENTAL", 24, 18, 490, 21, 12, Lime, true);
#elif BO1
        Caption("BLACK OPS   /   2010     \u2022     CAMPAIGN", 24, 18, 490, 21, 12, Lime, true);
#elif COD4
        Caption("COD4   /   2007     \u2022     CAMPAIGN", 24, 18, 490, 21, 12, Lime, true);
#elif WAW
        Caption("WORLD AT WAR   /   2008     \u2022     SINGLE PLAYER     \u2022     EXPERIMENTAL", 24, 18, 490, 21, 12, Lime, true);
#elif AW
        Caption("ADVANCED WARFARE   /   2014     \u2022     CAMPAIGN", 24, 18, 490, 21, 12, Lime, true);
#elif MW3
        Caption("MW3   /   2011     \u2022     CAMPAIGN", 24, 18, 490, 21, 12, Lime, true);
#else
        Caption("MW2   /   2009     \u2022     SINGLE PLAYER", 24, 18, 490, 21, 12, Lime, true);
#endif
        Caption("Ultrawide display", 22, 39, 490, 42, 29, Color.White, true);
        state = Caption("", 24, 83, 492, 24, 14, Muted);
        preview.SetBounds(26, 118, 488, 95);
        preview.BackColor = Slate;
        preview.Paint += DrawPreview;
        Controls.Add(preview);
        Caption("Aspect ratio and resolution", 24, 223, 492, 25, 15, Color.White, true);
        list.SetBounds(26, 254, 488, 32);
        list.Font = new Font("Segoe UI", 16, FontStyle.Regular, GraphicsUnit.Pixel);
        list.DropDownStyle = ComboBoxStyle.DropDownList;
        list.AccessibleName = "Aspect ratio and resolution";
        list.Items.AddRange(Game.Choices);
        Controls.Add(list);
        message = Caption("", 24, 288, 492, 74, 14, Muted);
        backupStatus = Caption("", 26, 361, 488, 39, 14, Lime, true);
        backupStatus.BackColor = Slate;
        backupStatus.Padding = new Padding(9, 0, 5, 0);
        backupStatus.TextAlign = ContentAlignment.MiddleLeft;
        apply = ActionButton("Apply patch", 278, true);
        restore = ActionButton("Restore original", 26, false);
        list.SelectedIndexChanged += delegate { RefreshButtons(); preview.Invalidate(); };
        apply.Click += delegate { RunChange(list.SelectedIndex); };
        restore.Click += delegate { RunChange(-1); };
        LoadState(null);
    }

    void DrawPreview(object sender, PaintEventArgs e)
    {
        if (list.SelectedIndex < 0) return;
        float h = preview.Height * .69f, w = h * Game.Choices[list.SelectedIndex].Ratio;
        float x = (preview.Width - w) / 2f, y = (preview.Height - h) / 2f;
        Graphics g = e.Graphics;
        g.SmoothingMode = SmoothingMode.AntiAlias;
        using (Brush tint = new SolidBrush(Color.FromArgb(49, Lime)))
        using (Pen line = new Pen(Lime, 1.5f))
        using (Brush center = new SolidBrush(Ink))
        using (StringFormat format = new StringFormat { Alignment = StringAlignment.Center, LineAlignment = StringAlignment.Center })
        {
            g.FillRectangle(tint, x, y, w, h);
            float middle = h * 16 / 9;
            g.FillRectangle(center, (preview.Width - middle) / 2, y, middle, h);
            g.DrawRectangle(line, x, y, w, h);
            g.DrawString(Game.Choices[list.SelectedIndex].Family, list.Font, Brushes.White,
                new RectangleF(x, y, w, h), format);
        }
    }

    void RefreshButtons()
    {
        list.Enabled = current >= -1;
#if WAW || COD4 || AW || BO1
        if (Game.RestoreOnly) list.Enabled = false;
#endif
        apply.Enabled = list.Enabled && list.SelectedIndex >= 0 && list.SelectedIndex != current;
        apply.BackColor = apply.Enabled ? Lime : Slate;
        apply.Text = current >= 0 && list.SelectedIndex == current ? "Already applied" : "Apply patch";
#if MW3
        if (current >= 0 && list.SelectedIndex == current)
        {
            apply.Enabled = true;
            apply.BackColor = Lime;
            apply.Text = Game.HudActive ? "Undo HUD fix" : "Apply HUD fix";
        }
#endif
#if MW2 || MW3 || COD4
        if (current >= 0 && list.SelectedIndex == current && !Game.MoviesActive)
        {
            apply.Enabled = true;
            apply.BackColor = Lime;
            apply.Text = "Update patch";
        }
#endif
        restore.Enabled = current >= 0;
#if COD4
        if (current == -1 && Game.MovieFile) restore.Enabled = true;
#endif
#if WAW || AW || BO1
        // Steam installs a mod file. Restore wording is only for an EXE edited by an older patcher.
        if (Game.SteamMode)
        {
            bool installed = current >= 0 && !Game.OldPatch;
            if (Game.OldPatch) { apply.Enabled = true; apply.BackColor = Lime; }
            apply.Text = !installed ? "Install mod" : list.SelectedIndex == current ? "Installed" : "Change ratio";
            restore.Text = Game.OldPatch ? "Restore original" : "Remove mod";
#if BO1 || WAW
            if (Game.Outdated && !Game.RestoreOnly && list.SelectedIndex == current)
            {
                apply.Enabled = true;
                apply.BackColor = Lime;
                apply.Text = "Update mod";
            }
#endif
        }
#endif
    }

    void LoadState(string result)
    {
        try
        {
            current = Game.Detect();
#if BO1
            // Antivirus could remove the file right after a successful install.
            if (result != null && current >= 0 != result.StartsWith("Mod installed", StringComparison.Ordinal)) result = null;
#endif
#if WAW
            bool saved = Game.CheckBackup(Game.SteamMode && !Game.OldPatch ? -1 : current);
#else
            bool saved = Game.CheckBackup(current);
#endif
            backupStatus.ForeColor = saved ? Lime : Color.White;
            backupStatus.Text = (saved ? "Backup verified" : "Auto backup on apply") + "    /    " + Game.BackupName;
            state.Text = "Installed    /    " + (current < 0 ? "Original 16:9" : Game.Choices[current].ToString());
#if AW
            backupStatus.ForeColor = current >= 0 ? Lime : Color.White;
            backupStatus.Text = current >= 0
                ? "Mod installed    /    hid.dll" : "Mod not installed    /    s1_sp64_ship.exe is never changed";
            state.Text = current >= 0 ? "Mod ratio    /    " + Game.Choices[current] : "Game ratio    /    Not changed";
#endif
#if BO1
            bool modded = current >= 0 && !Game.OldPatch;
            backupStatus.ForeColor = modded ? Lime : Color.White;
            backupStatus.Text = modded ? "Mod installed    /    XINPUT1_3.dll"
                : Game.OldPatch ? "BlackOps.exe has an older patch" : "Mod not installed    /    BlackOps.exe is original";
            state.Text = (modded ? "Mod ratio    /    " : Game.OldPatch ? "EXE patch    /    " : "Game ratio    /    ")
                + (current >= 0 ? Game.Choices[current].ToString() : "Original 16:9");
#endif
#if WAW
            if (Game.SteamMode && !Game.OldPatch)
            {
                backupStatus.ForeColor = current >= 0 ? Lime : Color.White;
                backupStatus.Text = current >= 0
                    ? "Mod installed    /    faultrep.dll" : "Mod not installed    /    CoDWaW.exe is never changed";
                state.Text = current >= 0 ? "Mod ratio    /    " + Game.Choices[current] : "Game ratio    /    Original 16:9";
            }
#endif
            list.SelectedIndex = current >= 0 ? current : Game.Preferred();
            message.ForeColor = Muted;
#if GHOSTS
#if GHOSTS_TEST
            message.Text = Game.GhostsNotice;
#else
            message.Text = result ?? (current >= 0
                ? "Campaign patch active. Try your native resolution on Auto or Wide 16:9. Close Ghosts before switching or restoring."
                : Game.GhostsNotice);
#endif
#elif BO2
            message.Text = result ?? (current >= 0
                ? "Experimental campaign patch detected. Close Black Ops II before switching presets or restoring the original."
                : "Steam build 26246181. In-game results are unverified. Applying the patch backs up t6sp.exe and invalidates its signature until restored.");
#elif BO1
            message.Text = Game.RestoreOnly
                ? "This BlackOps.exe is not the version the mod was made for. Click Remove mod."
                : result ?? (current < 0
                    ? "Install adds one file, XINPUT1_3.dll, to this folder. It sets the ratio and a small HUD margin. BlackOps.exe stays original."
                    : Game.OldPatch
                        ? "Click Install mod to switch from the older patch. It puts the original BlackOps.exe back, then adds the mod with a HUD margin."
                        : Game.Outdated
                            ? "The installed mod file is damaged or from another version. Click Update mod to replace it."
                            : "Ratio and HUD margin active. Keep the in-game aspect ratio on Auto. Close the game before changing or removing the mod. Remove the mod before playing multiplayer.");
#elif AW
            message.Text = Game.RestoreOnly
                ? "The game EXE has changed since this mod was made, so the mod does nothing. Click Remove mod."
                : result ?? (current >= 0
                    ? "Keep the in-game aspect ratio on Auto. Close the game before changing or removing the mod. Remove the mod before playing multiplayer."
                    : "Install adds one file, hid.dll, to this folder. Keep the in-game aspect ratio on Auto. Remove the mod before playing multiplayer.");
#elif WAW || COD4
            message.Text = Game.RestoreOnly
                ? (current >= 0
                    ? "Older patch detected on an unverified file. Only Restore original is available. Keep the backup in this folder."
                    : "Original matches the saved backup. Patching is disabled for this unverified file.")
                : result ?? (current >= 0
#if COD4
                    ? !Game.MoviesActive
                        ? "This patch is from an older version. Click Update patch to show movies in 16:9 with black sides. It adds one file, ddraw.dll. Close COD4 first."
                        : "Campaign patch active. Close COD4 before changes. Click Restore original before playing multiplayer: the movie file ddraw.dll would load there too."
#else
                    ? Game.OldPatch
                        ? "An older patcher changed CoDWaW.exe, which stops the game from starting. Close the game and click Install mod to fix it."
                        : Game.SteamMode
                            ? Game.Outdated
                            ? "The installed mod file is from an older version. Click Update mod to show movies in 16:9 with black sides. Close the game first."
                            : "Start the campaign from Steam as usual. Close the game before changing the ratio or removing the mod."
                            : "Experimental patch detected. Close the game before switching presets or restoring. Keep the backup in this folder."
#endif
                    : Game.ProfileMessage);
#elif MW3
            message.Text = current < 0
                ? (result ?? "Apply patch sets the aspect ratio, corrects the HUD and shows movies in 16:9. Use Auto or Wide 16:9. Your original iw5sp.exe is backed up before patching.")
                : !Game.MoviesActive
                    ? "This patch is from an older version. Click Update patch to show movies in 16:9 with black sides. Close MW3 first."
                : Game.HudActive
                    ? "HUD fix active. Undo HUD fix keeps the ratio and movie shape. Restore original removes everything. Close MW3 first."
                    : "Aspect ratio and movie shape only. Apply HUD fix to correct the HUD without changing your ratio. Selecting a different preset applies everything.";
#else
            message.Text = result ?? (current >= 0 && !Game.MoviesActive
                ? "This patch is from an older version. Click Update patch to show movies in 16:9 with black sides. Close MW2 first."
                : current >= 0
                ? "Your patch is active. Select another preset to switch ratios or restore the original file. Keep the in-game aspect ratio on Auto."
                : "Choose your in-game resolution above. Keep aspect ratio on Auto. Patching backs up iw4sp.exe and invalidates its digital signature until restored.");
#endif
        }
        catch (Exception ex)
        {
            current = -2;
            state.Text = "Check the game file and backup";
            backupStatus.ForeColor = Color.FromArgb(255, 199, 125);
            backupStatus.Text = "Expected backup    /    " + Game.BackupName;
#if WAW
            if (Game.SteamMode && !Game.OldPatch) backupStatus.Text = "Mod file    /    faultrep.dll";
#elif AW
            state.Text = "Check the game file";
            backupStatus.Text = "Mod file    /    hid.dll";
#elif BO1
            state.Text = "Check the game file";
            backupStatus.Text = "Mod file    /    XINPUT1_3.dll";
#endif
            list.SelectedIndex = Game.Choices.Length - 1;
            message.ForeColor = Color.FromArgb(255, 199, 125);
            message.Text = ex.Message;
#if AW || BO1
            if (result != null && result.StartsWith("Mod removed.", StringComparison.Ordinal)) message.Text = "Mod removed. " + ex.Message;
#endif
        }
        RefreshButtons();
    }

    void RunChange(int selection)
    {
        try
        {
            Game.Change(current, selection);
#if AW
            LoadState(selection < 0
                ? "Mod removed. The game is back to how it was. You can delete COD-Ultrawide-AW.log too."
                : "Mod installed. Start the campaign from Steam and keep the aspect ratio on Auto. To undo, close the game and click Remove mod.");
#elif BO1
            LoadState(selection < 0
                ? "Mod removed. BlackOps.exe is original. You can delete COD-Ultrawide-BO1.log too."
                : "Mod installed and BlackOps.exe is original. Start the campaign from Steam. To undo, close the game and click Remove mod.");
#else
#if WAW
            if (Game.SteamMode)
            {
                LoadState(selection < 0
                    ? "Mod removed. The game is back to its original 16:9."
                    : "Mod installed. Start the campaign from Steam and use your native resolution on Auto or Wide 16:9. To undo, close the game and click Remove mod.");
                return;
            }
#endif
#if GHOSTS_TEST
            LoadState(null);
#else
            LoadState(selection < 0
                ? "Original restored and verified. Your backup stays in this folder for future use."
                : "Patch verified. Use your native resolution on Auto or 16:9. To undo, close the game and click Restore original.");
#endif
#endif
        }
        catch (Exception ex)
        {
            LoadState(null);
            MessageBox.Show(this, ex.Message, Text, MessageBoxButtons.OK, MessageBoxIcon.Warning);
        }
    }

    [STAThread]
    static void Main()
    {
        Application.EnableVisualStyles();
        Application.SetCompatibleTextRenderingDefault(false);
        Application.Run(new MenuWindow());
    }
}
