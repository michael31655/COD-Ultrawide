using System;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Text;
using System.Windows.Forms;

internal static class Theme
{
    internal static readonly Color Back = Color.FromArgb(14, 17, 16);
    internal static readonly Color Header = Color.FromArgb(24, 29, 26);
    internal static readonly Color Panel = Color.FromArgb(24, 29, 27);
    internal static readonly Color Raised = Color.FromArgb(37, 44, 40);
    internal static readonly Color Line = Color.FromArgb(52, 61, 56);
    internal static readonly Color Edge = Color.FromArgb(112, 126, 116);
    internal static readonly Color Text = Color.FromArgb(238, 241, 235);
    internal static readonly Color Muted = Color.FromArgb(172, 183, 174);
    internal static readonly Color Dim = Color.FromArgb(139, 151, 142);
    internal static readonly Color Accent = Color.FromArgb(190, 210, 110);
    internal static readonly Color AccentHot = Color.FromArgb(211, 229, 138);
    internal static readonly Color AccentDown = Color.FromArgb(158, 178, 82);
    internal static readonly Color Ink = Color.FromArgb(17, 21, 14);
    internal static readonly Color Alert = Color.FromArgb(255, 190, 99);

    const string HeadFace = "Bahnschrift SemiBold Condensed", LabelFace = "Bahnschrift SemiBold", BodyFace = "Segoe UI";
    static readonly string head = Pick(HeadFace, "Segoe UI Semibold"), label = Pick(LabelFace, "Segoe UI Semibold"), body = Pick(BodyFace, "Tahoma");

    static string Pick(string wanted, string other)
    {
        foreach (string name in new[] { wanted, other })
            try { using (FontFamily f = new FontFamily(name)) return f.Name; }
            catch (ArgumentException) { }
        return FontFamily.GenericSansSerif.Name;
    }

    static Font Make(string face, float size, bool bold)
    {
        return new Font(face, size, bold ? FontStyle.Bold : FontStyle.Regular, GraphicsUnit.Pixel);
    }

    internal static Font Head(float size) { return Make(head, size, false); }
    internal static Font Label(float size) { return Make(label, size, false); }
    internal static Font Body(float size) { return Make(body, size, false); }

    internal const TextFormatFlags Plain = TextFormatFlags.NoPadding | TextFormatFlags.NoPrefix | TextFormatFlags.SingleLine;

    internal static Size Measure(Graphics g, string text, Font font)
    {
        return TextRenderer.MeasureText(g, text, font, new Size(int.MaxValue, int.MaxValue), Plain);
    }

    internal static int Write(Graphics g, string text, Font font, Point at, Color color)
    {
        TextRenderer.DrawText(g, text, font, at, color, Plain);
        return Measure(g, text, font).Width;
    }

    internal static GraphicsPath Cut(RectangleF r, float corner)
    {
        GraphicsPath path = new GraphicsPath();
        path.AddPolygon(new[] {
            new PointF(r.Left, r.Top), new PointF(r.Right, r.Top), new PointF(r.Right, r.Bottom - corner),
            new PointF(r.Right - corner, r.Bottom), new PointF(r.Left, r.Bottom) });
        return path;
    }

    internal static Color Mix(Color a, Color b, float part)
    {
        return Color.FromArgb((int)(a.R + (b.R - a.R) * part), (int)(a.G + (b.G - a.G) * part), (int)(a.B + (b.B - a.B) * part));
    }
}

internal sealed class ActionButton : Button
{
    internal bool Primary, Quiet;
    internal float Unit = 1;
    bool over, down;

    internal ActionButton(bool primary)
    {
        Primary = primary;
        SetStyle(ControlStyles.UserPaint | ControlStyles.AllPaintingInWmPaint | ControlStyles.OptimizedDoubleBuffer | ControlStyles.ResizeRedraw, true);
        Cursor = Cursors.Hand;
        BackColor = Theme.Back;
    }

    protected override void OnMouseEnter(EventArgs e) { over = true; Invalidate(); base.OnMouseEnter(e); }
    protected override void OnMouseLeave(EventArgs e) { over = false; Invalidate(); base.OnMouseLeave(e); }
    protected override void OnMouseDown(MouseEventArgs e) { down = e.Button == MouseButtons.Left; Invalidate(); base.OnMouseDown(e); }
    protected override void OnMouseUp(MouseEventArgs e) { down = false; Invalidate(); base.OnMouseUp(e); }
    protected override void OnKeyDown(KeyEventArgs e) { if (e.KeyCode == Keys.Space) { down = true; Invalidate(); } base.OnKeyDown(e); }
    protected override void OnKeyUp(KeyEventArgs e) { down = false; Invalidate(); base.OnKeyUp(e); }
    protected override void OnLostFocus(EventArgs e) { down = false; Invalidate(); base.OnLostFocus(e); }
    protected override void OnGotFocus(EventArgs e) { Invalidate(); base.OnGotFocus(e); }
    protected override void OnEnabledChanged(EventArgs e) { if (!Enabled) over = down = false; Invalidate(); base.OnEnabledChanged(e); }
    protected override void OnTextChanged(EventArgs e) { Invalidate(); base.OnTextChanged(e); }

    protected override void OnPaint(PaintEventArgs e)
    {
        Graphics g = e.Graphics;
        g.Clear(BackColor);
        Color fill, edge, ink;
        if (!Enabled) { fill = Quiet ? Theme.Back : Theme.Panel; edge = Theme.Line; ink = Theme.Dim; }
        else if (Primary) { fill = down ? Theme.AccentDown : over ? Theme.AccentHot : Theme.Accent; edge = fill; ink = Theme.Ink; }
        else if (Quiet) { fill = down ? Theme.Panel : over ? Theme.Raised : Theme.Back; edge = over || down ? Theme.Edge : Theme.Line; ink = over || down ? Theme.Text : Theme.Muted; }
        else { fill = down ? Theme.Back : over ? Theme.Mix(Theme.Raised, Theme.Edge, .3f) : Theme.Raised; edge = over || down ? Theme.Accent : Theme.Edge; ink = Theme.Text; }
        g.SmoothingMode = SmoothingMode.AntiAlias;
        float line = Math.Max(1, (float)Math.Floor(Unit)), half = line / 2;
        RectangleF box = new RectangleF(half, half, Width - line, Height - line);
        using (GraphicsPath shape = Theme.Cut(box, 10 * Unit))
        using (Brush b = new SolidBrush(fill))
        using (Pen p = new Pen(edge, line))
        {
            g.FillPath(b, shape);
            g.DrawPath(p, shape);
        }
        if (Focused && ShowFocusCues)
        {
            float inset = 3 * Unit;
            using (GraphicsPath ring = Theme.Cut(new RectangleF(inset, inset, Width - 2 * inset, Height - 2 * inset), 8.5f * Unit))
            using (Pen p = new Pen(Primary && Enabled ? Theme.Ink : Theme.Text, 2 * Unit)) g.DrawPath(p, ring);
        }
        g.SmoothingMode = SmoothingMode.Default;
        TextRenderer.DrawText(g, Text.ToUpperInvariant(), Font, ClientRectangle, ink,
            TextFormatFlags.HorizontalCenter | TextFormatFlags.VerticalCenter | TextFormatFlags.NoPrefix | TextFormatFlags.SingleLine);
    }
}

internal sealed class TextButton : Button
{
    bool over;

    internal TextButton()
    {
        SetStyle(ControlStyles.UserPaint | ControlStyles.AllPaintingInWmPaint | ControlStyles.OptimizedDoubleBuffer | ControlStyles.ResizeRedraw, true);
        Cursor = Cursors.Hand;
        BackColor = Theme.Back;
    }

    protected override void OnMouseEnter(EventArgs e) { over = true; Invalidate(); base.OnMouseEnter(e); }
    protected override void OnMouseLeave(EventArgs e) { over = false; Invalidate(); base.OnMouseLeave(e); }
    protected override void OnGotFocus(EventArgs e) { Invalidate(); base.OnGotFocus(e); }
    protected override void OnLostFocus(EventArgs e) { Invalidate(); base.OnLostFocus(e); }
    protected override void OnEnabledChanged(EventArgs e) { if (!Enabled) over = false; Invalidate(); base.OnEnabledChanged(e); }

    protected override void OnPaint(PaintEventArgs e)
    {
        e.Graphics.Clear(BackColor);
        Color ink = !Enabled ? Theme.Dim : over ? Theme.AccentHot : Theme.Accent;
        TextRenderer.DrawText(e.Graphics, Text, Font, ClientRectangle, ink,
            Theme.Plain | TextFormatFlags.Right | TextFormatFlags.VerticalCenter);
        if (Focused && ShowFocusCues)
            using (Pen p = new Pen(Theme.Text)) e.Graphics.DrawRectangle(p, 0, 0, Width - 1, Height - 1);
    }
}

internal sealed class TickBox : CheckBox
{
    internal float Unit = 1;
    bool over;

    internal TickBox()
    {
        SetStyle(ControlStyles.UserPaint | ControlStyles.AllPaintingInWmPaint | ControlStyles.OptimizedDoubleBuffer | ControlStyles.ResizeRedraw, true);
        Cursor = Cursors.Hand;
        BackColor = Theme.Back;
    }

    protected override void OnMouseEnter(EventArgs e) { over = true; Invalidate(); base.OnMouseEnter(e); }
    protected override void OnMouseLeave(EventArgs e) { over = false; Invalidate(); base.OnMouseLeave(e); }
    protected override void OnGotFocus(EventArgs e) { Invalidate(); base.OnGotFocus(e); }
    protected override void OnLostFocus(EventArgs e) { Invalidate(); base.OnLostFocus(e); }
    protected override void OnCheckedChanged(EventArgs e) { Invalidate(); base.OnCheckedChanged(e); }
    protected override void OnEnabledChanged(EventArgs e) { if (!Enabled) over = false; Invalidate(); base.OnEnabledChanged(e); }

    protected override void OnPaint(PaintEventArgs e)
    {
        Graphics g = e.Graphics;
        g.Clear(BackColor);
        int side = (int)Math.Round(16 * Unit), line = Math.Max(1, (int)Unit), gap = (int)Math.Round(8 * Unit);
        int text = Theme.Measure(g, Text, Font).Width, left = Width - text - gap - side - (int)Math.Round(4 * Unit), top = (Height - side) / 2;
        Rectangle box = new Rectangle(left, top, side, side);
        bool on = Checked;
        using (Brush b = new SolidBrush(on ? Enabled ? over ? Theme.AccentHot : Theme.Accent : Theme.Line : Theme.Raised)) g.FillRectangle(b, box);
        using (Pen p = new Pen(on && Enabled ? Theme.Accent : over ? Theme.Accent : Theme.Edge, line)) g.DrawRectangle(p, box);
        if (on)
        {
            g.SmoothingMode = SmoothingMode.AntiAlias;
            using (Pen p = new Pen(Enabled ? Theme.Ink : Theme.Muted, 2 * Unit))
                g.DrawLines(p, new[] { new PointF(left + 3.5f * Unit, top + 8.5f * Unit), new PointF(left + 6.8f * Unit, top + 11.8f * Unit), new PointF(left + 12.8f * Unit, top + 4.8f * Unit) });
            g.SmoothingMode = SmoothingMode.Default;
        }
        TextRenderer.DrawText(g, Text, Font, new Rectangle(left + side + gap, 0, text + gap, Height), Enabled ? Theme.Text : Theme.Dim,
            Theme.Plain | TextFormatFlags.VerticalCenter);
        if (Focused && ShowFocusCues)
            using (Pen p = new Pen(Theme.Text)) g.DrawRectangle(p, left - (int)(4 * Unit), 0, Width - 1 - left + (int)(4 * Unit), Height - 1);
    }
}

internal sealed class DropList : ComboBox
{
    internal float Unit = 1;
    internal Font Strong;
    bool over;

    internal DropList()
    {
        SetStyle(ControlStyles.UserPaint | ControlStyles.AllPaintingInWmPaint | ControlStyles.OptimizedDoubleBuffer | ControlStyles.ResizeRedraw, true);
        DrawMode = DrawMode.OwnerDrawFixed;
        DropDownStyle = ComboBoxStyle.DropDownList;
        FlatStyle = FlatStyle.Flat;
        MaxDropDownItems = 16;
        BackColor = Theme.Raised;
        ForeColor = Theme.Text;
        Cursor = Cursors.Hand;
    }

    protected override void OnMouseEnter(EventArgs e) { over = true; Invalidate(); base.OnMouseEnter(e); }
    protected override void OnMouseLeave(EventArgs e) { over = false; Invalidate(); base.OnMouseLeave(e); }
    protected override void OnGotFocus(EventArgs e) { Invalidate(); base.OnGotFocus(e); }
    protected override void OnLostFocus(EventArgs e) { Invalidate(); base.OnLostFocus(e); }
    protected override void OnDropDownClosed(EventArgs e) { Invalidate(); base.OnDropDownClosed(e); }
    protected override void OnSelectedIndexChanged(EventArgs e) { Invalidate(); base.OnSelectedIndexChanged(e); }
    protected override void OnEnabledChanged(EventArgs e) { if (!Enabled) over = false; Invalidate(); base.OnEnabledChanged(e); }

    void Row(Graphics g, Preset p, Rectangle r, Color strong, Color text)
    {
        TextFormatFlags flags = Theme.Plain | TextFormatFlags.VerticalCenter | TextFormatFlags.EndEllipsis | TextFormatFlags.PreserveGraphicsTranslateTransform;
        int left = r.Left + (int)Math.Round(14 * Unit);
        if (p.Family != "")
        {
            int column = (int)Math.Round(64 * Unit);
            TextRenderer.DrawText(g, p.Family, Strong ?? Font, new Rectangle(left, r.Top, column, r.Height), strong, flags);
            left += column;
        }
        TextRenderer.DrawText(g, p.Modes.Replace(Title.Gap, "   /   "), Font, new Rectangle(left, r.Top, r.Right - left, r.Height), text, flags);
    }

    protected override void OnPaint(PaintEventArgs e)
    {
        Graphics g = e.Graphics;
        bool open = Enabled && (over || DroppedDown);
        g.Clear(Enabled ? open ? Theme.Mix(Theme.Raised, Theme.Edge, .22f) : Theme.Raised : Theme.Panel);
        int line = Math.Max(1, (int)Unit), arrow = (int)Math.Round(36 * Unit);
        Color strong = Enabled ? Theme.Accent : Theme.Dim, text = Enabled ? Theme.Text : Theme.Dim;
        if (SelectedIndex >= 0) Row(g, (Preset)Items[SelectedIndex], new Rectangle(0, 0, Width - arrow, Height), strong, text);
        using (Pen p = new Pen(!Enabled ? Theme.Line : open || Focused && ShowFocusCues ? Theme.Accent : Theme.Edge, line * (Focused && ShowFocusCues ? 2 : 1)))
        {
            p.Alignment = PenAlignment.Inset;
            g.DrawRectangle(p, 0, 0, Width - (p.Width > 1 ? 0 : 1), Height - (p.Width > 1 ? 0 : 1));
        }
        g.SmoothingMode = SmoothingMode.AntiAlias;
        float x = Width - arrow / 2f - 2 * Unit, y = Height / 2f;
        using (Pen p = new Pen(strong, 1.8f * Unit))
            g.DrawLines(p, new[] { new PointF(x - 5 * Unit, y - 2.5f * Unit), new PointF(x, y + 2.5f * Unit), new PointF(x + 5 * Unit, y - 2.5f * Unit) });
    }

    protected override void OnDrawItem(DrawItemEventArgs e)
    {
        if (e.Index < 0) return;
        bool hot = (e.State & DrawItemState.Selected) != 0;
        using (BufferedGraphics buffer = BufferedGraphicsManager.Current.Allocate(e.Graphics, e.Bounds))
        {
            using (Brush b = new SolidBrush(hot ? Theme.Accent : Theme.Raised)) buffer.Graphics.FillRectangle(b, e.Bounds);
            Row(buffer.Graphics, (Preset)Items[e.Index], e.Bounds, hot ? Theme.Ink : Theme.Accent, hot ? Theme.Ink : Theme.Text);
            buffer.Render();
        }
    }
}

internal sealed class InfoLabel : Label
{
    internal float Unit = 1;
    internal Color Mark = Theme.Dim;

    internal InfoLabel()
    {
        SetStyle(ControlStyles.UserPaint | ControlStyles.AllPaintingInWmPaint | ControlStyles.OptimizedDoubleBuffer | ControlStyles.ResizeRedraw | ControlStyles.SupportsTransparentBackColor, true);
        BackColor = Color.Transparent;
        UseMnemonic = false;
    }

    protected override void OnPaint(PaintEventArgs e)
    {
        Graphics g = e.Graphics;
        int size = (int)Math.Round(8 * Unit), x = Padding.Left - (int)Math.Round(18 * Unit);
        using (Brush b = new SolidBrush(Mark)) g.FillRectangle(b, x, (Height - size) / 2, size, size);
        x = Padding.Left;
        string[] parts = Text.Split(new[] { Title.Gap }, StringSplitOptions.None);
        for (int i = 0; i < parts.Length; i++)
        {
            if (i > 0)
            {
                using (Pen p = new Pen(Theme.Edge)) g.DrawLine(p, x + 10 * Unit, Height / 2f - 6 * Unit, x + 10 * Unit, Height / 2f + 6 * Unit);
                x += (int)Math.Round(20 * Unit);
            }
            int width = Theme.Measure(g, parts[i], Font).Width;
            TextRenderer.DrawText(g, parts[i], Font, new Rectangle(x, 0, width + size, Height), i == 0 ? ForeColor : Theme.Muted, Theme.Plain | TextFormatFlags.VerticalCenter);
            x += width;
        }
    }
}

internal sealed class TextLabel : Label
{
    internal float Unit = 1;
    internal Color Mark = Color.Empty;
    internal bool Wraps;

    internal TextLabel()
    {
        SetStyle(ControlStyles.UserPaint | ControlStyles.AllPaintingInWmPaint | ControlStyles.OptimizedDoubleBuffer | ControlStyles.ResizeRedraw | ControlStyles.SupportsTransparentBackColor, true);
        BackColor = Color.Transparent;
        ForeColor = Theme.Text;
        TextAlign = ContentAlignment.MiddleLeft;
        UseMnemonic = false;
    }

    protected override void OnPaint(PaintEventArgs e)
    {
        Rectangle area = new Rectangle(Padding.Left, 0, Width - Padding.Left, Height);
        TextFormatFlags flags = Theme.Plain | TextFormatFlags.VerticalCenter | (TextAlign == ContentAlignment.MiddleRight ? TextFormatFlags.Right : 0);
        if (Wraps)
        {
            flags = TextFormatFlags.NoPadding | TextFormatFlags.NoPrefix | TextFormatFlags.WordBreak | TextFormatFlags.EndEllipsis;
            int height = Math.Min(Height, TextRenderer.MeasureText(e.Graphics, Text, Font, new Size(area.Width, int.MaxValue), flags & ~TextFormatFlags.EndEllipsis).Height);
            area = new Rectangle(area.X, (Height - height) / 2, area.Width, height);
        }
        if (!Mark.IsEmpty)
        {
            int size = (int)Math.Round(8 * Unit), line = Theme.Measure(e.Graphics, "X", Font).Height;
            using (Brush b = new SolidBrush(Mark)) e.Graphics.FillRectangle(b, 0, area.Y + ((Wraps ? line : area.Height) - size) / 2, size, size);
        }
        TextRenderer.DrawText(e.Graphics, Text, Font, area, ForeColor, flags);
    }
}
