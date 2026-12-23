// Compile together with MW2-Ultrawide.cs and /define:MW3.
// Verified build profile with fixed offsets and a known hash, like the MW2 target.
using System;
using System.Diagnostics;
using System.IO;
using System.Security.Cryptography;
using System.Text.RegularExpressions;

[assembly: System.Reflection.AssemblyTitle("MW3 Ultrawide")]
[assembly: System.Reflection.AssemblyProduct("COD Ultrawide - Modern Warfare 3")]
[assembly: System.Reflection.AssemblyDescription("Single-player ultrawide patcher for iw5sp.exe, Steam build 24615914.")]
[assembly: System.Reflection.AssemblyVersion("1.0.0.0")]

internal static partial class Game
{
    // Resolve from this assembly, never from a shortcut's working directory.
    static readonly string Folder = Path.GetDirectoryName(typeof(Game).Assembly.Location);
    static readonly string Target = Path.Combine(Folder, "iw5sp.exe");
    static readonly string Backup = Target + ".original-24615914.bak";
    const string Original = "A97D2BBC7E495E4CF1A3B7E9A021E25B2C7B461D63F2B88D3CFE8782E8DC1023";
    const int Size = 5625400;
    // The aspect selector (x64 function at RVA 0x1BDA40) stores the chosen ratio
    // into [rbx+0x18] of a mode struct. Two branches write 16/9 as an immediate
    // ("mov dword ptr [rbx+0x18], 0x3FE38E39"): the explicit 16:9 setting and the
    // Auto branch (floor(16*height/width+0.5) < 10). Every ultrawide preset lands
    // in the Auto branch, so both immediates must be patched together.
    const int OffsetExplicit = 0x1BCEF3, OffsetAuto = 0x1BCFDC;
    // Two further 16/9 copies live in .rdata: a cvar default table at 0x3F6CC8
    // and a descending ratio table at 0x45C2D0. Leave them untouched, like the
    // MW2 numeric table at 0x3661D0. A global byte replacement would hit both.

    // MW3 single-player settings live in players2, not players. Best effort only:
    // an unreadable or unusual config falls back to the last preset.
    internal static int Preferred()
    {
        try
        {
            string cfg = Path.Combine(Folder, "players2", "config.cfg");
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
            throw new IOException("Place MW3-Ultrawide.exe in the same folder as iw5sp.exe, then reopen it.");
        if ((info.Attributes & FileAttributes.ReparsePoint) != 0)
            throw new IOException("Use the actual game files in this folder. File links are unsupported.");
        if (info.Length != Size)
            throw new IOException("Unexpected file size for " + info.Name + ". Requires Steam build 24615914.");
        return File.ReadAllBytes(file);
    }

    // Only the two renderer immediates. Leave the .rdata tables alone.
    static void SetRatio(byte[] bytes, float ratio)
    {
        byte[] value = BitConverter.GetBytes(ratio);
        Buffer.BlockCopy(value, 0, bytes, OffsetExplicit, 4);
        Buffer.BlockCopy(value, 0, bytes, OffsetAuto, 4);
    }

    // Accept only a known preset (at both offsets) or stock. Check every other
    // byte against the original build by normalizing in memory. A file whose two
    // constants disagree was modified outside this tool and fails closed.
    internal static int Detect()
    {
        byte[] bytes = Read(Target);
        float value = BitConverter.ToSingle(bytes, OffsetExplicit);
        if (BitConverter.ToSingle(bytes, OffsetAuto) != value)
            throw new IOException("Unknown version or modification. Only Steam build 24615914 is supported.");
        int index = Array.FindIndex(Choices, p => p.Ratio == value);
        SetRatio(bytes, 16f / 9f);
        if ((index < 0 && value != 16f / 9f) || Hash(bytes) != Original)
            throw new IOException("Unknown version or modification. Only Steam build 24615914 is supported.");
        return index;
    }

    internal static void Change(int expected, int selection)
    {
        if (selection < -1 || selection >= Choices.Length)
            throw new ArgumentOutOfRangeException("selection");
        if (Process.GetProcessesByName("iw5sp").Length > 0)
            throw new IOException("Close MW3 before changing the game file.");
        if (Detect() != expected)
            throw new IOException("The game file changed. Reopen the patcher.");
        if (selection == expected) return;

        if (!File.Exists(Backup))
        {
            if (expected != -1)
                throw new IOException("The original backup is missing. Restore the backup beside iw5sp.exe or verify the game files in Steam.");
            File.Copy(Target, Backup, false);
        }
        byte[] output = Read(Backup);
        if (Hash(output) != Original)
            throw new IOException("The backup does not match the original Steam file. No changes made.");
        if (selection >= 0) SetRatio(output, Choices[selection].Ratio);
        string wanted = Hash(output);
        string temp = Target + "." + Guid.NewGuid().ToString("N") + ".tmp";
        try
        {
            using (FileStream stream = new FileStream(temp, FileMode.CreateNew, FileAccess.Write))
            {
                stream.Write(output, 0, output.Length);
                stream.Flush(true);
            }
            if (Hash(Read(temp)) != wanted || Detect() != expected)
                throw new IOException("Verification failed before replacement. Reopen the patcher.");
            File.Replace(temp, Target, null);
            if (Hash(Read(Target)) != wanted)
                throw new IOException("Verification failed after replacement. Keep the original backup.");
        }
        finally { if (File.Exists(temp)) File.Delete(temp); }
    }
}
