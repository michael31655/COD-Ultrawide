Add-Type -AssemblyName System.Windows.Forms, System.Drawing
if (!('OffScreen' -as [type])) {
    Add-Type -ReferencedAssemblies System.Windows.Forms, System.Drawing -TypeDefinition @'
using System;
using System.Drawing;
using System.Drawing.Imaging;
using System.Runtime.InteropServices;
using System.Windows.Forms;
public static class OffScreen
{
    [DllImport("user32.dll")] static extern bool ShowWindow(IntPtr window, int how);
    [DllImport("user32.dll")] static extern bool PrintWindow(IntPtr window, IntPtr dc, uint how);
    [DllImport("user32.dll")] static extern IntPtr SetThreadDpiAwarenessContext(IntPtr context);
    [DllImport("dwmapi.dll")] static extern int DwmSetWindowAttribute(IntPtr window, int name, ref int value, int size);
    public static void Aware() { SetThreadDpiAwarenessContext(new IntPtr(-4)); }
    public static void Show(Form form)
    {
        Rectangle screen = Screen.PrimaryScreen.WorkingArea;
        form.ShowInTaskbar = false;
        form.StartPosition = FormStartPosition.Manual;
        form.Location = screen.Location;
        int cloak = 1;
        if (DwmSetWindowAttribute(form.Handle, 13, ref cloak, 4) != 0) throw new InvalidOperationException("The test window could not be hidden.");
        ShowWindow(form.Handle, 8);
        Application.DoEvents();
    }
    static bool Painted(Bitmap all)
    {
        int black = 0, count = 0;
        for (int y = all.Height / 10; y < all.Height - 20; y += 9)
            for (int x = 20; x < all.Width - 20; x += 9) { count++; if ((all.GetPixel(x, y).ToArgb() & 0xFFFFFF) == 0) black++; }
        return black * 20 < count;
    }
    public static void Save(Form form, string file)
    {
        using (Bitmap all = new Bitmap(form.Width, form.Height))
        {
            for (int i = 0; ; i++)
            {
                form.Refresh();
                Application.DoEvents();
                System.Threading.Thread.Sleep(30);
                using (Graphics g = Graphics.FromImage(all))
                {
                    IntPtr dc = g.GetHdc();
                    PrintWindow(form.Handle, dc, 2);
                    g.ReleaseHdc(dc);
                }
                if (Painted(all)) break;
                if (i == 20) throw new InvalidOperationException("The window was not painted: " + file);
            }
            all.Save(file, ImageFormat.Png);
        }
    }
}
'@
}
[OffScreen]::Aware()
$windowFlags = [Reflection.BindingFlags]'NonPublic,Public,Instance,Static'
function New-InstallerWindow($Assembly) { [Activator]::CreateInstance($Assembly.GetType('MenuWindow', $true), $true) }
function Get-Part($Form, [string]$Name) { $Form.GetType().GetField($Name, $windowFlags).GetValue($Form) }
function Invoke-Window($Form, [string]$Name, $Values = @()) { [void]$Form.GetType().GetMethod($Name, $windowFlags).Invoke($Form, [object[]]$Values) }
function Set-WindowScale($Form, [double]$Scale) { Invoke-Window $Form 'Arrange' @([single]$Scale) }
