using System;
using System.Diagnostics;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.IO;
using System.Security.Cryptography;
using System.Text.RegularExpressions;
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
#if !WAW && !MW3 && !COD4
#if !BO1 && !BO2 && !GHOSTS
    const string ProcessName = "iw4sp";
    const string GameTitle = "MW2";
    const string PatcherName = "MW2-Ultrawide.exe";
    const string SteamBuild = "25374375";
    const string Original = "2F8C9CFDA1B8C0FB308FD9719577154E8222FC7654F5E8F1BF54579BCA69D805";
    const int Size = 4480056, Offset = 0x384088;
#endif
    const string GameFile = ProcessName + ".exe";
    // Resolve from this assembly, never from a shortcut's working directory.
    static readonly string Folder = Path.GetDirectoryName(typeof(Game).Assembly.Location);
    static readonly string Target = Path.Combine(Folder, GameFile);
    static readonly string Backup = Target + ".original-" + SteamBuild + ".bak";
#endif
    internal static readonly Preset[] Choices = {
        new Preset("21:9", 2560, 1080, "    /    5120 x 2160"),
        new Preset("21:9", 3440, 1440),
        new Preset("24:10", 3840, 1600),
        new Preset("32:10", 3840, 1200, "    /    5120 x 1600"),
        new Preset("32:9", 3840, 1080, "    /    5120 x 1440    /    7680 x 2160")
    };

#if !WAW && !MW3 && !COD4
    internal static int Preferred()
    {
#if BO2 || GHOSTS
        // No profile parsing for these games. Leave the resolution choice to the player.
        return Choices.Length - 1;
#else
        try
        {
            string cfg = Path.Combine(Folder, "players", "config.cfg");
            if (File.Exists(cfg) && new FileInfo(cfg).Length < 1048576)
            {
                Match m = Regex.Match(File.ReadAllText(cfg), @"(?im)^\s*seta\s+r_mode\s+""(\d{3,5})x(\d{3,5})""");
                if (m.Success)
                {
                    float value = (float)int.Parse(m.Groups[1].Value) / int.Parse(m.Groups[2].Value);
                    for (int i = 0; i < Choices.Length; i++)
                        if (Choices[i].Ratio == value) return i;
                }
            }
        }
        catch (IOException) { }
        catch (UnauthorizedAccessException) { }
        return Choices.Length - 1;
#endif
    }

    static string Hash(byte[] bytes)
    {
        using (SHA256 sha = SHA256.Create())
            return BitConverter.ToString(sha.ComputeHash(bytes)).Replace("-", "");
    }

    static byte[] Read(string file)
    {
        FileInfo info = new FileInfo(file);
        if (!info.Exists)
            throw new IOException("Place " + PatcherName + " in the same folder as " + GameFile + ", then reopen it.");
        if ((info.Attributes & FileAttributes.ReparsePoint) != 0)
            throw new IOException("Use the actual game files in this folder. File links are unsupported.");
        if (info.Length != Size)
            throw new IOException("Unexpected file size for " + info.Name + ". Requires Steam build " + SteamBuild + ".");
        return File.ReadAllBytes(file);
    }

    static void SetRatio(byte[] bytes, float ratio)
    {
        // Only the renderer constant. On MW2 the table at 0x3661D0 is unrelated.
        Buffer.BlockCopy(BitConverter.GetBytes(ratio), 0, bytes, Offset, 4);
    }

    // Accept only a known preset (including the first 32:9 patch) or stock.
    // Check every other byte against the original build by normalizing in memory.
    internal static int Detect()
    {
        byte[] bytes = Read(Target);
        float value = BitConverter.ToSingle(bytes, Offset);
        int index = Array.FindIndex(Choices, p => p.Ratio == value);
        SetRatio(bytes, 16f / 9f);
        if ((index < 0 && value != 16f / 9f) || Hash(bytes) != Original)
            throw new IOException("Unknown version or modification. Only Steam build " + SteamBuild + " is supported.");
        return index;
    }

    internal static void Change(int expected, int selection)
    {
        if (selection < -1 || selection >= Choices.Length)
            throw new ArgumentOutOfRangeException("selection");
        if (Process.GetProcessesByName(ProcessName).Length > 0)
            throw new IOException("Close " + GameTitle + " before changing the game file.");
        if (Detect() != expected)
            throw new IOException("The game file changed. Reopen the patcher.");
        if (selection == expected) return;

        ChangeFromBackup(expected, Original, delegate(byte[] output)
        {
            if (selection >= 0) SetRatio(output, Choices[selection].Ratio);
        }, () => Detect() == expected);
    }
#endif
    internal static string BackupName { get { return Path.GetFileName(Backup); } }

    static IOException MissingBackup()
    {
        return new IOException("The original backup is missing. Put " + BackupName +
            " back in this folder or verify the game files in Steam.");
    }

    // Read-only menu check. Never make a backup just by opening the window.
    internal static bool CheckBackup(int current)
    {
        if (Directory.Exists(Backup))
            throw new IOException("A folder is using the backup name. Move that folder before applying a patch.");
        if (!File.Exists(Backup))
        {
            if (current != -1) throw MissingBackup();
            return false;
        }
#if WAW || COD4
        // Inspect already compared the backup with the current unpatched bytes.
        string expected = observedOriginal;
#else
        string expected = Original;
#endif
        VerifiedOriginal(expected);
        return true;
    }

    static byte[] VerifiedOriginal(string originalHash)
    {
        byte[] bytes = Read(Backup);
        if (Hash(bytes) != originalHash)
            throw new IOException("The backup does not match the original game file. No changes made.");
        return bytes;
    }

    // Publish only complete, verified files. The final rename for a new backup
    // never overwrites another file, even if two patchers start at once.
    static void Stage(byte[] bytes, string wanted, Action<string> commit)
    {
        string temp = Target + "." + Guid.NewGuid().ToString("N") + ".tmp";
        bool created = false;
        try
        {
            using (FileStream stream = new FileStream(temp, FileMode.CreateNew, FileAccess.Write, FileShare.None))
            {
                created = true;
                stream.Write(bytes, 0, bytes.Length);
                stream.Flush(true);
            }
            if (Hash(Read(temp)) != wanted)
                throw new IOException("Temporary file did not pass verification. No changes made.");
            commit(temp);
            created = false;
        }
        finally { if (created) File.Delete(temp); }
    }

    static void ChangeFromBackup(int expected, string originalHash, Action<byte[]> edit, Func<bool> unchanged)
    {
        if (!File.Exists(Backup))
        {
            if (expected != -1) throw MissingBackup();
            if (Directory.Exists(Backup))
                throw new IOException("A folder is using the backup name. No changes made.");
            byte[] original = Read(Target);
            if (Hash(original) != originalHash)
                throw new IOException("The game file changed. Reopen the patcher.");
            Stage(original, originalHash, temp => File.Move(temp, Backup));
        }

        // Keep the verified backup readable but locked against writes and deletion
        // throughout replacement. Restoring also leaves that original in place.
        using (File.Open(Backup, FileMode.Open, FileAccess.Read, FileShare.Read))
        {
            byte[] output = VerifiedOriginal(originalHash);
            edit(output);
            string wanted = Hash(output);
            Stage(output, wanted, delegate(string temp)
            {
                if (!unchanged())
                    throw new IOException("The game file changed. Reopen the patcher.");
                File.Replace(temp, Target, null);
            });
            if (Hash(Read(Target)) != wanted)
                throw new IOException("Verification failed after replacement. Keep " + BackupName + ".");
        }
    }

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
        Text = "Ghosts Ultrawide - Experimental (simulation only)";
#elif GHOSTS
        Text = "Ghosts Ultrawide - Experimental";
#elif BO2
        Text = "Black Ops II Ultrawide - Experimental";
#elif BO1
        Text = "Black Ops Ultrawide - Experimental";
#elif COD4
        Text = "Call of Duty 4 Ultrawide - Experimental";
#elif WAW
        Text = "World at War Ultrawide - Experimental";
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
        Caption("GHOSTS   /   2013     \u2022     CAMPAIGN     \u2022     EXPERIMENTAL", 24, 18, 490, 21, 12, Lime, true);
#elif BO2
        Caption("BLACK OPS II   /   2012     \u2022     CAMPAIGN     \u2022     EXPERIMENTAL", 24, 18, 490, 21, 12, Lime, true);
#elif BO1
        Caption("BLACK OPS   /   2010     \u2022     SINGLE PLAYER     \u2022     EXPERIMENTAL", 24, 18, 490, 21, 12, Lime, true);
#elif COD4
        Caption("COD4   /   2007     \u2022     SINGLE PLAYER     \u2022     EXPERIMENTAL", 24, 18, 490, 21, 12, Lime, true);
#elif WAW
        Caption("WORLD AT WAR   /   2008     \u2022     SINGLE PLAYER     \u2022     EXPERIMENTAL", 24, 18, 490, 21, 12, Lime, true);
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
#if WAW || COD4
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
        restore.Enabled = current >= 0;
    }

    void LoadState(string result)
    {
        try
        {
            current = Game.Detect();
            bool saved = Game.CheckBackup(current);
            backupStatus.ForeColor = saved ? Lime : Color.White;
            backupStatus.Text = (saved ? "Backup verified" : "Auto backup on apply") + "    /    " + Game.BackupName;
            state.Text = "Installed    /    " + (current < 0 ? "Original 16:9" : Game.Choices[current].ToString());
            list.SelectedIndex = current >= 0 ? current : Game.Preferred();
            message.ForeColor = Muted;
#if GHOSTS
#if GHOSTS_TEST
            message.Text = Game.GhostsNotice;
#else
            message.Text = result ?? (current >= 0
                ? "Experimental campaign patch detected. Try your native resolution on Auto or Wide 16:9. Close Ghosts before switching or restoring."
                : Game.GhostsNotice);
#endif
#elif BO2
            message.Text = result ?? (current >= 0
                ? "Experimental campaign patch detected. Close Black Ops II before switching presets or restoring the original."
                : "Steam build 26246181. In-game results are unverified. Applying the patch backs up t6sp.exe and invalidates its signature until restored.");
#elif BO1
            message.Text = result ?? (current >= 0
                ? "Experimental patch detected. Use Auto or Wide 16:9. Close Black Ops before switching presets or restoring your backup."
                : "Steam build 87954. In-game results are unverified. Applying the patch backs up BlackOps.exe and invalidates its signature until restored.");
#elif WAW || COD4
            message.Text = Game.RestoreOnly
                ? (current >= 0
                    ? "Older patch detected on an unverified file. Only Restore original is available. Keep the backup in this folder."
                    : "Original matches the saved backup. Patching is disabled for this unverified file.")
                : result ?? (current >= 0
                    ? "Experimental patch detected. Close the game before switching presets or restoring. Keep the backup in this folder."
                    : Game.ProfileMessage);
#elif MW3
            message.Text = current < 0
                ? (result ?? "Apply patch sets the aspect ratio and corrects the HUD. Use Auto or Wide 16:9. Your original iw5sp.exe is backed up before patching.")
                : Game.HudActive
                    ? "HUD fix active. Undo HUD fix keeps your aspect ratio. Restore original removes both changes. Close MW3 first."
                    : "Aspect ratio only. Apply HUD fix to correct the HUD without changing your ratio. Selecting a different preset applies both changes.";
#else
            message.Text = result ?? (current >= 0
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
            list.SelectedIndex = Game.Choices.Length - 1;
            message.ForeColor = Color.FromArgb(255, 199, 125);
            message.Text = ex.Message;
        }
        RefreshButtons();
    }

    void RunChange(int selection)
    {
        try
        {
            Game.Change(current, selection);
#if GHOSTS_TEST
            LoadState(null);
#else
            LoadState(selection < 0
                ? "Original restored and verified. Your backup stays in this folder for future use."
                : "Patch verified. Use your native resolution on Auto or 16:9. To undo, close the game and click Restore original.");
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
