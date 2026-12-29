using System;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Windows.Forms;

internal sealed class FovSlider : Control
{
    internal readonly int Minimum = Title.FovLow, Maximum = Title.FovHigh;
    internal float Unit = 1;
    internal Font Small;
    int number, stock;
    bool over, held;

    internal event EventHandler ValueChanged;

    internal FovSlider(int stock)
    {
        this.stock = stock;
        number = stock;
        SetStyle(ControlStyles.UserPaint | ControlStyles.AllPaintingInWmPaint | ControlStyles.OptimizedDoubleBuffer | ControlStyles.ResizeRedraw | ControlStyles.Selectable, true);
        BackColor = Theme.Back;
        Cursor = Cursors.Hand;
        TabStop = true;
        AccessibleRole = AccessibleRole.Slider;
        AccessibleName = "Field of view";
    }

    internal int Value
    {
        get { return number; }
        set
        {
            int next = Math.Max(Minimum, Math.Min(Maximum, value));
            if (next == number) return;
            number = next;
            Invalidate();
            AccessibilityNotifyClients(AccessibleEvents.ValueChange, -1);
            if (ValueChanged != null) ValueChanged(this, EventArgs.Empty);
        }
    }

    float Side { get { return 9 * Unit; } }
    float At(int value) { return Side + (Width - 1 - 2 * Side) * (value - Minimum) / (Maximum - Minimum); }

    void Follow(int x)
    {
        Value = Minimum + (int)Math.Round((x - Side) * (Maximum - Minimum) / (Width - 1 - 2 * Side));
    }

    protected override void OnMouseDown(MouseEventArgs e)
    {
        base.OnMouseDown(e);
        if (e.Button != MouseButtons.Left) return;
        Focus();
        held = true;
        Follow(e.X);
        Invalidate();
    }
    protected override void OnMouseMove(MouseEventArgs e) { if (held) Follow(e.X); base.OnMouseMove(e); }
    protected override void OnMouseUp(MouseEventArgs e) { held = false; Invalidate(); base.OnMouseUp(e); }
    protected override void OnMouseCaptureChanged(EventArgs e) { held = held && Capture; Invalidate(); base.OnMouseCaptureChanged(e); }
    protected override void OnMouseEnter(EventArgs e) { over = true; Invalidate(); base.OnMouseEnter(e); }
    protected override void OnMouseLeave(EventArgs e) { over = false; Invalidate(); base.OnMouseLeave(e); }
    protected override void OnMouseWheel(MouseEventArgs e)
    {
        if (Focused) Value += Math.Sign(e.Delta);
        base.OnMouseWheel(e);
    }
    protected override void OnGotFocus(EventArgs e) { Invalidate(); base.OnGotFocus(e); }
    protected override void OnLostFocus(EventArgs e) { held = false; Invalidate(); base.OnLostFocus(e); }
    protected override void OnEnabledChanged(EventArgs e) { over = held = false; Invalidate(); base.OnEnabledChanged(e); }

    protected override bool IsInputKey(Keys key)
    {
        switch (key & Keys.KeyCode)
        {
            case Keys.Left: case Keys.Right: case Keys.Up: case Keys.Down: case Keys.Home: case Keys.End: case Keys.PageUp: case Keys.PageDown: return true;
        }
        return base.IsInputKey(key);
    }

    protected override void OnKeyDown(KeyEventArgs e)
    {
        switch (e.KeyCode)
        {
            case Keys.Left: case Keys.Down: Value--; break;
            case Keys.Right: case Keys.Up: Value++; break;
            case Keys.PageDown: Value -= 5; break;
            case Keys.PageUp: Value += 5; break;
            case Keys.Home: Value = Minimum; break;
            case Keys.End: Value = Maximum; break;
            default: base.OnKeyDown(e); return;
        }
        e.Handled = true;
    }

    protected override void OnPaint(PaintEventArgs e)
    {
        Graphics g = e.Graphics;
        g.Clear(BackColor);
        float middle = 13 * Unit, thick = 4 * Unit, x = At(number), start = At(Minimum), end = At(Maximum);
        Color fill = Enabled ? over || held ? Theme.AccentHot : Theme.Accent : Theme.Line;
        using (Brush b = new SolidBrush(Theme.Line)) g.FillRectangle(b, start, middle - thick / 2, end - start, thick);
        using (Brush b = new SolidBrush(fill)) g.FillRectangle(b, start, middle - thick / 2, x - start, thick);
        using (Pen p = new Pen(Theme.Edge, Math.Max(1, (int)Unit)))
            for (int v = Minimum; v <= Maximum; v += 5)
            {
                float t = (float)Math.Round(At(v));
                if (Math.Abs(t - x) < 8 * Unit || v == stock) continue;
                g.DrawLine(p, t, middle + 9 * Unit, t, middle + (v % 10 == 5 ? 14 : 12) * Unit);
            }
        using (Brush b = new SolidBrush(Enabled ? Theme.Text : Theme.Dim))
        {
            float own = At(stock);
            g.SmoothingMode = SmoothingMode.AntiAlias;
            g.FillPolygon(b, new[] { new PointF(own, middle + 13 * Unit), new PointF(own + 4 * Unit, middle + 19 * Unit), new PointF(own - 4 * Unit, middle + 19 * Unit) });
        }
        Color ink = Enabled ? Theme.Muted : Theme.Dim;
        int row = (int)Math.Round(middle + 21 * Unit), pad = (int)Math.Round(4 * Unit);
        string first = Minimum.ToString(), last = Maximum.ToString(), mark = stock + "  GAME'S OWN";
        if (stock != Minimum) Theme.Write(g, first, Small, new Point((int)start - pad, row), ink);
        Theme.Write(g, last, Small, new Point((int)Math.Ceiling(end) + pad - Theme.Measure(g, last, Small).Width, row), ink);
        int back = stock == Minimum ? pad : Theme.Measure(g, stock.ToString(), Small).Width / 2;
        Theme.Write(g, mark, Small, new Point((int)At(stock) - back, row), Enabled ? Theme.Text : Theme.Dim);

        float w = 11 * Unit, h = 22 * Unit;
        RectangleF grip = new RectangleF(x - w / 2, middle - h / 2, w, h);
        using (GraphicsPath shape = Theme.Cut(grip, 4 * Unit))
        using (Brush b = new SolidBrush(Enabled ? held ? Theme.AccentHot : over ? Theme.AccentHot : Theme.Accent : Theme.Dim))
        using (Pen gap = new Pen(BackColor, 3 * Unit))
        {
            g.DrawPath(gap, shape);
            g.FillPath(b, shape);
        }
        using (Pen p = new Pen(Theme.Ink, Unit)) g.DrawLine(p, x, middle - 4 * Unit, x, middle + 4 * Unit);
        if (Focused && ShowFocusCues)
            using (Pen p = new Pen(Theme.Text, 1.6f * Unit)) g.DrawRectangle(p, grip.X - 3 * Unit, grip.Y - 1 * Unit, grip.Width + 6 * Unit, grip.Height + 2 * Unit);
    }

    protected override AccessibleObject CreateAccessibilityInstance() { return new Spoken(this); }

    sealed class Spoken : ControlAccessibleObject
    {
        readonly FovSlider slider;
        internal Spoken(FovSlider slider) : base(slider) { this.slider = slider; }
        public override AccessibleRole Role { get { return AccessibleRole.Slider; } }
        public override string Value
        {
            get { return slider.Value.ToString(); }
            set { int v; if (slider.Enabled && int.TryParse(value, out v)) slider.Value = v; }
        }
    }
}
