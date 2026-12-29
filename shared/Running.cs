using System;
using System.Diagnostics;

internal static class Running
{
    internal static Func<string, bool> Named = delegate(string name) { return Process.GetProcessesByName(name).Length != 0; };
}
