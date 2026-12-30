using System;
using System.Collections.Generic;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Runtime.InteropServices;
using System.Windows.Forms;

internal sealed class MenuWindow : Form
{
    const string BorderlessName = "Borderless fullscreen";
    const int Wide = 640, Side = 32, Inner = Wide - 2 * Side;
    readonly Title title = new ThisTitle();
    readonly DropList list = new DropList();
    readonly PreviewPanel preview = new PreviewPanel();
    readonly InfoLabel backupStatus = new InfoLabel();
    readonly TextLabel message = new TextLabel { Wraps = true }, listTitle = new TextLabel(), fovTitle = new TextLabel(), fovNumber = new TextLabel(), fovView = new TextLabel();
    readonly ActionButton apply = new ActionButton(true), restore = new ActionButton(false), vram;
    readonly TickBox borderless;
    readonly TextLabel only;
    readonly FovSlider fov;
    readonly TextButton fovReset;
    readonly List<Font> fonts = new List<Font>();
    Font heading, ghost;
    float unit = 1;
    bool once, loading;
    int current = -2, fovShown, asked = int.MinValue;

    [DllImport("dwmapi.dll")] static extern int DwmSetWindowAttribute(IntPtr window, int name, ref int value, int size);
    [DllImport("user32.dll")] static extern int GetDpiForWindow(IntPtr window);
    [StructLayout(LayoutKind.Sequential)] struct Box { internal int Left, Top, Right, Bottom; }

    internal MenuWindow()
    {
        Text = title.Window;
        AccessibleDescription = title.Name + ", " + title.Year + ", campaign";
        AutoScaleMode = AutoScaleMode.None;
        StartPosition = FormStartPosition.CenterScreen;
        FormBorderStyle = FormBorderStyle.FixedSingle;
        MaximizeBox = false;
        ShowIcon = false;
        DoubleBuffered = true;
        BackColor = Theme.Back;
        ForeColor = Theme.Text;

        listTitle.Text = "Aspect ratio and resolution";
        list.AccessibleName = "Aspect ratio and resolution";
        list.Items.AddRange(Game.Choices);
        if (Game.Choices.Length == 1)
        {
            only = new TextLabel { Text = Game.Choices[0].Modes };
            list.Visible = false;
        }
        preview.AccessibleName = "Screen shape";
        List<Control> all = new List<Control> { listTitle, list };
        if (only != null) all.Add(only);

        if (title.HasBorderless)
        {
            borderless = new TickBox { Text = BorderlessName };
            borderless.CheckedChanged += delegate { Touched(); };
            all.Add(borderless);
        }
        if (title.HasFov)
        {
            fovTitle.Text = "Field of view";
            fov = new FovSlider(title.FovStock);
            fov.ValueChanged += delegate { Touched(); };
            fovReset = new TextButton();
            fovReset.Click += delegate { fov.Value = title.FovOwn; };
            all.AddRange(new Control[] { fovTitle, fovNumber, fov, fovReset, fovView });
        }
        all.AddRange(new Control[] { preview, message, backupStatus, apply, restore });
        if (title.ExtraText != null)
        {
            vram = new ActionButton(false);
            vram.Click += delegate { RunVram(); };
            all.Add(vram);
        }
        for (int i = 0; i < all.Count; i++) all[i].TabIndex = i;
        message.AccessibleRole = AccessibleRole.Alert;
        fovNumber.ForeColor = Theme.Accent;
        fovView.TextAlign = ContentAlignment.MiddleRight;
        Controls.AddRange(all.ToArray());

        list.SelectedIndexChanged += delegate { Touched(); };
        apply.Click += delegate { RunChange(list.SelectedIndex); };
        restore.Click += delegate { RunChange(-1); };
        Arrange(FirstUnit());
        LoadState(null);
    }

    static float FirstUnit()
    {
        using (Graphics g = Graphics.FromHwnd(IntPtr.Zero)) return g.DpiX / 96f;
    }

    int S(float value) { return (int)Math.Round(value * unit); }

    void Put(Control control, float x, float y, float w, float h)
    {
        control.SetBounds(S(x), S(y), S(x + w) - S(x), S(y + h) - S(y));
    }

    Font Keep(Font font) { fonts.Add(font); return font; }

    void Arrange(float scale)
    {
        SuspendLayout();
        unit = scale;
        List<Font> old = new List<Font>(fonts);
        fonts.Clear();
        Font body = Keep(Theme.Body(S(14))), section = Keep(Theme.Label(S(14))), button = Keep(Theme.Label(S(15)));
        heading = Keep(Theme.Head(S(42)));
        ghost = Keep(Theme.Head(S(112)));
        Font small = Keep(Theme.Label(S(11)));
        foreach (Control c in new Control[] { message, backupStatus, fovView }) c.Font = body;
        listTitle.Font = fovTitle.Font = section;
        apply.Font = restore.Font = button;
        apply.Unit = restore.Unit = preview.Unit = list.Unit = message.Unit = backupStatus.Unit = unit;
        preview.Font = small;
        list.Font = Keep(Theme.Body(S(15)));
        list.Strong = Keep(Theme.Label(S(15)));
        list.ItemHeight = S(32);

        const float top = HeaderHeight + 20, box = 116;
        Put(listTitle, Side, top, borderless == null ? 320 : 204, 24);
        if (borderless != null) { borderless.Font = body; borderless.Unit = unit; Put(borderless, Side + 210, top, Inner - 206, 24); }
        Put(preview, Side, top + 32, Inner, box);
        list.SetBounds(S(Side), S(top + 40 + box), S(Wide - Side) - S(Side), list.Height);
        float y = top + 40 + box + (only == null ? 38 : 24);
        if (only != null) { only.Font = body; Put(only, Side, top + 40 + box, Inner, 24); }
        if (title.HasFov)
        {
            fovNumber.Font = Keep(Theme.Head(S(44)));
            fov.Small = small;
            fov.Unit = unit;
            fovReset.Font = Keep(Theme.Body(S(13)));
            Put(fovTitle, Side, y + 22, 360, 24);
            Put(fovReset, Wide - Side - 200, y + 22, 200, 24);
            float row = y + 78;
            Put(fovNumber, Side - 1, row - 22, 68, 50);
            Put(fov, Side + 68, row - 13, 350, 50);
            Put(fovView, Wide - Side - 150, row - 12, 150, 24);
            y += 114;
        }
        message.Padding = backupStatus.Padding = new Padding(S(18), 0, 0, 0);
        Put(message, Side, y + 12, Inner, 44);
        Put(backupStatus, Side, y + 12, Inner, 44);
        y += 66;
        float half = (Inner - 16) / 2f;
        Put(restore, Side, y, half, 46);
        Put(apply, Side + half + 16, y, half, 46);
        y += 46;
        if (vram != null)
        {
            vram.Font = Keep(Theme.Label(S(13)));
            vram.Quiet = true;
            vram.Unit = unit;
            Put(vram, Side, y + 10, Inner, 34);
            y += 44;
        }
        ClientSize = new Size(S(Wide), S(y + Side));
        ResumeLayout(true);
        Invalidate(true);
        foreach (Font f in old) f.Dispose();
    }

    const float HeaderHeight = 108;

    protected override void OnHandleCreated(EventArgs e)
    {
        base.OnHandleCreated(e);
        try
        {
            int on = 1, color = ColorTranslator.ToWin32(Theme.Header);
            if (DwmSetWindowAttribute(Handle, 20, ref on, 4) != 0) DwmSetWindowAttribute(Handle, 19, ref on, 4);
            DwmSetWindowAttribute(Handle, 35, ref color, 4);
        }
        catch (DllNotFoundException) { }
        catch (EntryPointNotFoundException) { }
        try
        {
            float actual = GetDpiForWindow(Handle) / 96f;
            if (actual >= 1 && actual != unit) Arrange(actual);
        }
        catch (EntryPointNotFoundException) { }
    }

    protected override void WndProc(ref Message m)
    {
        if (m.Msg == 0x02E0)
        {
            Box box = (Box)Marshal.PtrToStructure(m.LParam, typeof(Box));
            Arrange(((int)(long)m.WParam & 0xFFFF) / 96f);
            Location = new Point(box.Left, box.Top);
            return;
        }
        base.WndProc(ref m);
    }

    protected override void OnPaint(PaintEventArgs e)
    {
        Graphics g = e.Graphics;
        int header = S(HeaderHeight), line = Math.Max(1, (int)unit);
        using (Brush b = new LinearGradientBrush(new Rectangle(0, 0, Width, header + 1), Theme.Header, Theme.Mix(Theme.Header, Theme.Raised, .8f), 0f))
            g.FillRectangle(b, 0, 0, ClientSize.Width, header);
        Rectangle fade = new Rectangle(0, 0, ClientSize.Width, header);
        g.TextRenderingHint = System.Drawing.Text.TextRenderingHint.AntiAlias;
        using (Brush b = new LinearGradientBrush(fade, Color.FromArgb(76, Theme.Edge), Color.FromArgb(22, Theme.Edge), 90f))
        using (StringFormat right = new StringFormat(StringFormat.GenericTypographic) { Alignment = StringAlignment.Far })
            g.DrawString(title.Year, ghost, b, new PointF(S(Wide - Side), (header - ghost.GetHeight(g)) / 2 + S(19)), right);
        g.TextRenderingHint = System.Drawing.Text.TextRenderingHint.SystemDefault;
        using (Brush b = new SolidBrush(Theme.Line)) g.FillRectangle(b, 0, header - line, ClientSize.Width, line);
        using (Brush b = new SolidBrush(Theme.Accent)) g.FillRectangle(b, 0, header - S(3), S(Side + 56), S(3));

        string name = title.Name.ToUpperInvariant();
        Theme.Write(g, name, heading, new Point(S(Side - 1), (header - Theme.Measure(g, name, heading).Height) / 2), Theme.Text);
        base.OnPaint(e);
    }

    void Touched()
    {
        if (once && !loading) Say("", Theme.Text, Theme.Dim, false);
        RefreshButtons();
    }

    void Say(string text, Color color, Color mark, bool passing)
    {
        message.Text = text;
        message.ForeColor = color;
        message.Mark = mark;
        message.Visible = text != "";
        backupStatus.Visible = text == "";
        once = passing;
    }

    void RefreshButtons()
    {
        bool open = current >= -1 && !title.RestoreOnly, on;
        list.Enabled = open;
        if (borderless != null)
        {
            string closed = current == -2 ? null : title.BorderlessClosed(list.SelectedIndex);
            borderless.Enabled = open && closed == null;
            borderless.Text = BorderlessName + (closed == null ? "" : " (" + closed + ")");
        }
        Choice choice = new Choice { Current = current, Selected = list.SelectedIndex,
            FovMoved = fov != null && title.FovOpen && fov.Value != fovShown, Borderless = WantsBorderless };
        apply.Text = title.ApplyText(choice, out on);
        apply.Enabled = on;
        restore.Text = OnlyModeLeft ? "Undo screen mode" : title.RestoreText;
        restore.Enabled = OnlyModeLeft || current >= -1 && title.RestoreOn(current);
        if (vram != null)
        {
            vram.Text = title.ExtraText;
            vram.Enabled = title.ExtraOn;
        }
        Preset shape = list.SelectedIndex < 0 ? null : Game.Choices[list.SelectedIndex];
        preview.Shape = shape;
        if (fov == null) return;
        fov.Enabled = open && title.FovOpen;
        int own = current == -2 ? title.FovStock : title.FovOwn;
        fovReset.Text = own == title.FovStock ? "Use the game's " + own : "Back to your former " + own;
        fovReset.Enabled = fov.Enabled && fov.Value != own;
        fovNumber.Text = fov.Value.ToString();
        fovNumber.ForeColor = fov.Enabled ? Theme.Accent : Theme.Dim;
        fovView.ForeColor = fov.Enabled ? Theme.Text : Theme.Muted;
        fovView.Text = current != -2 && !title.FovOpen ? title.FovClosed : shape == null ? "" : Horizontal(fov.Value, shape.Ratio) + "\u00B0 wide on " + shape.Shape;
    }

    internal static int Horizontal(int number, float ratio)
    {
        return (int)Math.Round(2 * Math.Atan(ratio * .75 * Math.Tan(number * Math.PI / 360)) * 180 / Math.PI);
    }

    bool WantsBorderless { get { return borderless != null && borderless.Enabled && borderless.Checked; } }

    bool OnlyModeLeft { get { return current < 0 && title.BorderlessLeft && (current == -2 || !title.RestoreOn(current)); } }

    void LoadState(string result)
    {
        int wanted = asked;
        asked = int.MinValue;
        loading = true;
        try
        {
            current = Game.Detect();
            FillList();
            if (title.ChecksResult && wanted != int.MinValue && current >= 0 != wanted >= 0) result = null;
            bool good, alert = title.Attention(current);
            backupStatus.Text = title.Status(current, out good);
            backupStatus.Mark = good ? Theme.Accent : Theme.Dim;
            list.SelectedIndex = current >= 0 ? current : Game.Preferred();
            if (borderless != null) borderless.Checked = title.Borderless;
            if (fov != null) { fovShown = title.FovNow(current >= 0); int kept = current >= 0 ? 0 : title.FovKept; fov.Value = kept == 0 ? fovShown : kept; }
            string hint = title.Message(current);
            if (hint == "" && OnlyModeLeft) hint = "The mod is gone, but the screen mode it set is still there. Click Undo screen mode.";
            Say(title.RestoreOnly ? title.RestoreOnlyMessage(current) : result ?? hint,
                alert ? Theme.Alert : Theme.Text, alert ? Theme.Alert : Theme.Accent, result != null && !alert);
        }
        catch (Exception ex)
        {
            current = -2;
            FillList();
            backupStatus.Mark = Theme.Alert;
            backupStatus.Text = title.BrokenStatus;
            list.SelectedIndex = Game.Choices.Length - 1;
            if (fov != null) fov.Value = fovShown = title.FovStock;
            Say(title.ModMode && result != null && result.StartsWith("Mod removed.", StringComparison.Ordinal) ? "Mod removed. " + ex.Message : ex.Message, Theme.Alert, Theme.Alert, false);
        }
        loading = false;
        RefreshButtons();
        Invalidate();
    }

    void FillList()
    {
        while (list.Items.Count < Game.Choices.Length) list.Items.Add(Game.Choices[list.Items.Count]);
    }

    void RunVram()
    {
        try { LoadState(title.RunExtra()); }
        catch (Exception ex) { Refused(ex); }
    }

    void RunChange(int selection)
    {
        try
        {
            if (selection < 0 && OnlyModeLeft)
            {
                title.UndoBorderless();
                LoadState(null);
                Say("The former screen settings are back.", Theme.Text, Theme.Accent, true);
                return;
            }
            int number = fov == null || !title.FovOpen || selection < 0 || fov.Value == fovShown ? 0 : fov.Value;
            bool same = selection == current && !title.Attention(current);
            bool window = WantsBorderless, mode = borderless != null && selection >= 0 && window != title.Borderless;
            if (mode || selection < 0 && title.BorderlessLeft) title.CheckBorderless();
            int had = fov == null || selection >= 0 ? 0 : title.FovSet;
            title.Change(current, selection, number, window);
            if (had != 0 || fov != null && selection >= 0) title.KeepFov(had);
            string screen = mode ? title.SetBorderless(window) : null;
            if (selection < 0) title.UndoBorderless();
            string done = title.Done(selection, window);
            string extra = number == 0 ? screen : screen == null ? title.FovDone(number) : title.FovDone(number) + " " + screen;
            if (extra != null)
            {
                done = same ? extra : done + " " + extra;
                if (TooTall(done)) done = (title.ModMode ? "Mod installed. " : "Patch installed. ") + extra;
            }
            asked = selection;
            LoadState(done);
        }
        catch (Exception ex) { Refused(ex); }
    }

    bool TooTall(string text)
    {
        return TextRenderer.MeasureText(text, message.Font, new Size(message.Width - message.Padding.Left, 0), TextFormatFlags.WordBreak | TextFormatFlags.NoPrefix).Height > message.Height;
    }

    void Refused(Exception ex)
    {
        LoadState(null);
        Say(ex.Message, Theme.Alert, Theme.Alert, current != -2);
        if (TooTall(ex.Message)) MessageBox.Show(this, ex.Message, Text, MessageBoxButtons.OK, MessageBoxIcon.Warning);
    }

    [STAThread]
    static void Main()
    {
        Application.EnableVisualStyles();
        Application.SetCompatibleTextRenderingDefault(false);
        Application.Run(new MenuWindow());
    }
}

internal sealed class PreviewPanel : Control
{
    internal float Unit = 1;
    Preset shape;

    internal PreviewPanel()
    {
        SetStyle(ControlStyles.UserPaint | ControlStyles.AllPaintingInWmPaint | ControlStyles.OptimizedDoubleBuffer | ControlStyles.ResizeRedraw, true);
        SetStyle(ControlStyles.Selectable, false);
        BackColor = Theme.Panel;
        TabStop = false;
        AccessibleRole = AccessibleRole.Graphic;
    }

    internal Preset Shape { set { if (shape == value) return; shape = value; AccessibleDescription = value == null ? "" : value.Shape + ", with a 16:9 screen in the middle"; Invalidate(); } }

    protected override void OnPaint(PaintEventArgs e)
    {
        Graphics g = e.Graphics;
        g.Clear(BackColor);
        float line = Math.Max(1, (float)Math.Floor(Unit));
        if (shape == null) return;
        float inset = (float)Math.Round(10 * Unit), corner = (float)Math.Round(9 * Unit), right = Width - 1 - inset, low = Height - 1 - inset;
        using (Pen p = new Pen(Theme.Edge, line))
        {
            g.DrawLines(p, new[] { new PointF(inset, inset + corner), new PointF(inset, inset), new PointF(inset + corner, inset) });
            g.DrawLines(p, new[] { new PointF(right - corner, inset), new PointF(right, inset), new PointF(right, inset + corner) });
            g.DrawLines(p, new[] { new PointF(inset, low - corner), new PointF(inset, low), new PointF(inset + corner, low) });
            g.DrawLines(p, new[] { new PointF(right - corner, low), new PointF(right, low), new PointF(right, low - corner) });
        }
        float h = (float)Math.Round(80 * Unit), w = (float)Math.Round(h * Math.Min(4.2f, shape.Ratio)), x = (float)Math.Round((Width - w) / 2), y = (float)Math.Round((Height - h) / 2);
        float middle = (float)Math.Round(Math.Min(w, h * 16 / 9)), left = (float)Math.Round((Width - middle) / 2);
        using (Brush b = new HatchBrush(HatchStyle.WideUpwardDiagonal, Theme.Mix(BackColor, Theme.Accent, .3f), Theme.Mix(BackColor, Theme.Accent, .12f))) g.FillRectangle(b, x, y, w, h);
        using (Brush b = new SolidBrush(Theme.Back)) g.FillRectangle(b, left, y, middle, h);
        using (Pen p = new Pen(Theme.Mix(BackColor, Theme.Accent, .55f), line)) { g.DrawLine(p, left, y, left, y + h); g.DrawLine(p, left + middle, y, left + middle, y + h); }
        using (Pen p = new Pen(Theme.Accent, line)) g.DrawRectangle(p, x, y, w, h);
        TextRenderer.DrawText(g, "16:9", Font, Rectangle.Round(new RectangleF(left, y, middle, h)), Theme.Muted,
            TextFormatFlags.HorizontalCenter | TextFormatFlags.VerticalCenter | TextFormatFlags.NoPrefix | TextFormatFlags.SingleLine);
    }
}
