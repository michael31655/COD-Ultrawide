Add-Type @'
using System; using System.Runtime.InteropServices;
public static class X { [DllImport("kernel32",CharSet=CharSet.Ansi)] public static extern IntPtr LoadLibraryA(string s); [DllImport("kernel32",CharSet=CharSet.Ansi)] static extern IntPtr GetProcAddress(IntPtr m,string n);
 [UnmanagedFunctionPointer(CallingConvention.StdCall)] delegate int CB(IntPtr g,IntPtr d,IntPtr n,IntPtr c,IntPtr m); [UnmanagedFunctionPointer(CallingConvention.StdCall)] delegate int EnumEx(CB cb,IntPtr c,int f); [UnmanagedFunctionPointer(CallingConvention.StdCall)] delegate int Create(IntPtr g,out IntPtr d,ref Guid i,IntPtr u);
 public static string Run(string p){ IntPtr m=LoadLibraryA(p); int n=0; int r=((EnumEx)Marshal.GetDelegateForFunctionPointer(GetProcAddress(m,"DirectDrawEnumerateExA"),typeof(EnumEx)))((a,b,c,d,e)=>{n++;return 1;},IntPtr.Zero,1); Guid g=new Guid("15e65ec0-3b9c-11d2-b92f-00609797ea5b"); IntPtr o; int s=((Create)Marshal.GetDelegateForFunctionPointer(GetProcAddress(m,"DirectDrawCreateEx"),typeof(Create)))(IntPtr.Zero,out o,ref g,IntPtr.Zero); return "bits "+IntPtr.Size*8+", enumerate "+r+" with "+n+" devices, create "+s+" object "+(o!=IntPtr.Zero); } }
'@
[X]::Run('E:\Local AI Projects\MW2 patch\games\COD4\movies\ddraw.dll')
