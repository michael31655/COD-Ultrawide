if (!('OpenList' -as [type])) {
    Add-Type -ReferencedAssemblies System.Windows.Forms, System.Drawing -TypeDefinition @'
using System;
using System.Drawing;
using System.Runtime.InteropServices;
using System.Windows.Forms;
public static class OpenList
{
    [StructLayout(LayoutKind.Sequential)] struct Box { public int Left, Top, Right, Bottom; }
    [StructLayout(LayoutKind.Sequential)] struct Info { public int Size; public Box Item, Button; public int State; public IntPtr Combo, Edit, List; }
    [DllImport("user32.dll")] static extern bool GetComboBoxInfo(IntPtr combo, ref Info info);
    [DllImport("user32.dll")] static extern bool GetWindowRect(IntPtr window, out Box box);
    [DllImport("user32.dll")] static extern bool GetClientRect(IntPtr window, out Box box);
    [DllImport("user32.dll")] static extern bool PrintWindow(IntPtr window, IntPtr dc, uint how);
    [DllImport("user32.dll")] static extern bool UpdateWindow(IntPtr window);
    [DllImport("user32.dll")] public static extern IntPtr SendMessage(IntPtr window, int message, IntPtr a, IntPtr b);
    [DllImport("dwmapi.dll")] static extern int DwmSetWindowAttribute(IntPtr window, int name, ref int value, int size);
    public static IntPtr Open(ComboBox combo)
    {
        Info info = new Info();
        info.Size = Marshal.SizeOf(typeof(Info));
        if (!GetComboBoxInfo(combo.Handle, ref info)) throw new InvalidOperationException("No list.");
        int cloak = 1;
        if (DwmSetWindowAttribute(info.List, 13, ref cloak, 4) != 0) throw new InvalidOperationException("The list could not be hidden.");
        combo.DroppedDown = true;
        Wait();
        return info.List;
    }
    public static void Wait() { for (int i = 0; i < 6; i++) { Application.DoEvents(); System.Threading.Thread.Sleep(15); } }
    public static void Point(IntPtr list, int x, int y) { SendMessage(list, 0x200, IntPtr.Zero, (IntPtr)(y << 16 | x)); UpdateWindow(list); Wait(); }
    public static void Click(IntPtr list, int x, int y) { Point(list, x, y); SendMessage(list, 0x201, (IntPtr)1, (IntPtr)(y << 16 | x)); SendMessage(list, 0x202, IntPtr.Zero, (IntPtr)(y << 16 | x)); Wait(); }
    public static void Top(IntPtr list, int row) { SendMessage(list, 0x197, (IntPtr)row, IntPtr.Zero); UpdateWindow(list); Wait(); }
    public static int FirstRow(IntPtr list) { return (int)SendMessage(list, 0x18E, IntPtr.Zero, IntPtr.Zero); }
    public static Size Inside(IntPtr list) { Box b; GetClientRect(list, out b); return new Size(b.Right, b.Bottom); }
    public static Bitmap Picture(IntPtr list)
    {
        Box b;
        GetWindowRect(list, out b);
        Bitmap all = new Bitmap(b.Right - b.Left, b.Bottom - b.Top);
        using (Graphics g = Graphics.FromImage(all)) { IntPtr dc = g.GetHdc(); PrintWindow(list, dc, 2); g.ReleaseHdc(dc); }
        return all;
    }
    public static int Ink(Bitmap all, int top, int height)
    {
        int edge = 2, count = 0;
        Color back = all.GetPixel(edge + 3, top + 3);
        for (int y = top + 2; y < top + height - 2 && y < all.Height - edge; y++)
            for (int x = edge + 3; x < all.Width - 24; x++)
            {
                Color c = all.GetPixel(x, y);
                if (Math.Abs(c.R - back.R) + Math.Abs(c.G - back.G) + Math.Abs(c.B - back.B) > 120) count++;
            }
        return count;
    }
}
'@
}
function Get-ListRows($List, $Combo) {
    $shown = [int]([OpenList]::Inside($List).Height / $Combo.ItemHeight); $first = [OpenList]::FirstRow($List)
    for ($try = 0; $try -lt 25; $try++) {
        $picture = [OpenList]::Picture($List)
        $rows = @(for ($k = 0; $k -lt $shown -and $first + $k -lt $Combo.Items.Count; $k++) { [OpenList]::Ink($picture, 1 + $k * $Combo.ItemHeight, $Combo.ItemHeight) })
        $picture.Dispose()
        if (!@($rows | Where-Object { $_ -lt 250 }).Count) { break }
        [OpenList]::Wait()
    }
    return $rows
}
function Test-List($Form, $Combo) {
    $before = $Combo.SelectedIndex; $all = $Combo.Items.Count
    foreach ($s in 1, 1.25, 1.5, 2) {
        Set-WindowScale $Form $s; $h = $Combo.ItemHeight; $bad = @(); $least = 250 * $s
        $list = [OpenList]::Open($Combo)
        $rows = @(Get-ListRows $list $Combo); if ($rows.Count -ne $all -or @($rows | Where-Object { $_ -lt $least }).Count) { $bad += "opened: $rows" }
        for ($i = $all - 1; $i -ge 0; $i--) { [OpenList]::Point($list, 60, $i * $h + 8); $rows = @(Get-ListRows $list $Combo); if ($rows.Count -ne $all -or @($rows | Where-Object { $_ -lt $least }).Count) { $bad += "mouse on ${i}: $rows" } }
        $Combo.DroppedDown = $false; [OpenList]::Wait()
        Check "list at $([int]($s * 100))%: all $all entries readable, also under the mouse $($bad -join '; ')" ($bad.Count -eq 0)
    }
    Set-WindowScale $Form 1; $h = $Combo.ItemHeight; $bad = @(); $most = $Combo.MaxDropDownItems; $Combo.MaxDropDownItems = 3
    $list = [OpenList]::Open($Combo)
    foreach ($top in @(0..($all - 3)) + @(($all - 3)..0)) { [OpenList]::Top($list, $top); $rows = @(Get-ListRows $list $Combo); if ([OpenList]::FirstRow($list) -ne $top -or $rows.Count -ne 3 -or @($rows | Where-Object { $_ -lt 250 }).Count) { $bad += "from ${top}: $rows" } }
    $Combo.DroppedDown = $false; $Combo.MaxDropDownItems = $most; [OpenList]::Wait()
    Check "list scrolled up and down: entries stay readable $($bad -join '; ')" ($bad.Count -eq 0)
    $bad = @()
    for ($i = 0; $i -lt $all; $i++) { $list = [OpenList]::Open($Combo); [OpenList]::Click($list, 60, $i * $h + 8); if ($Combo.SelectedIndex -ne $i -or $Combo.DroppedDown) { $bad += "$i gave $($Combo.SelectedIndex)" } }
    Check "a click picks the entry under the mouse $($bad -join '; ')" ($bad.Count -eq 0)
    $Combo.SelectedIndex = $before
}
