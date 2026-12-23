// Compile together with MW2-Ultrawide.cs and /define:WAW.
// This build uses a conservative data layout heuristic, not a verified game hash.
using System;
using System.Diagnostics;
using System.IO;
using System.Security.Cryptography;
using System.Text;

[assembly: System.Reflection.AssemblyTitle("World at War Ultrawide - Experimental")]
[assembly: System.Reflection.AssemblyProduct("COD Ultrawide - World at War (Experimental)")]
[assembly: System.Reflection.AssemblyDescription("Experimental single-player patcher. Tested on simulated files only.")]
[assembly: System.Reflection.AssemblyVersion("1.0.0.0")]

internal static partial class Game
{
    static readonly string Folder = Path.GetDirectoryName(typeof(Game).Assembly.Location);
    static readonly string Target = Path.Combine(Folder, "CoDWaW.exe");
    static readonly string Backup = Target + ".ultrawide.bak";
    const float Stock = 16f / 9f;
    static string observed;

    internal static int Preferred() { return Choices.Length - 1; }

    static string Hash(byte[] data)
    {
        using (SHA256 sha = SHA256.Create())
            return BitConverter.ToString(sha.ComputeHash(data));
    }

    static byte[] Read(string file)
    {
        FileInfo info = new FileInfo(file);
        if (!info.Exists)
            throw new IOException("Place WaW-Ultrawide-Experimental.exe in the same folder as CoDWaW.exe and reopen it.");
        if ((info.Attributes & FileAttributes.ReparsePoint) != 0)
            throw new IOException("File links are unsupported. Use the original game file and backup.");
        if (info.Length < 1024 || info.Length > 64 * 1024 * 1024)
            throw new IOException("Unexpected file size. Use an unmodified World at War single-player EXE.");
        return File.ReadAllBytes(file);
    }

    static void Require(bool condition)
    {
        if (!condition) throw new IOException("Unrecognized file. This test build requires a 32-bit World at War single-player EXE.");
    }

    // Only consider aligned floats in initialized, non-executable data. A renderer
    // candidate needs both other display ratios nearby. Never replace every match.
    static int Locate(byte[] bytes)
    {
        int pe = BitConverter.ToInt32(bytes, 60);
        Require(bytes[0] == 'M' && bytes[1] == 'Z' && pe >= 64 && pe <= bytes.Length - 26);
        Require(BitConverter.ToInt32(bytes, pe) == 0x4550 &&
                BitConverter.ToUInt16(bytes, pe + 4) == 0x14c &&
                BitConverter.ToUInt16(bytes, pe + 24) == 0x10b &&
                (BitConverter.ToUInt16(bytes, pe + 22) & 0x2002) == 2);
        int count = BitConverter.ToUInt16(bytes, pe + 6);
        int optional = BitConverter.ToUInt16(bytes, pe + 20);
        int table = pe + 24 + optional;
        Require(count > 0 && count <= 96 && optional >= 96 && table + 40 * count <= bytes.Length);
        int found = -1;
        bool aspect = false, game = false;
        for (int s = 0; s < count; s++)
        {
            int h = table + 40 * s;
            int size = BitConverter.ToInt32(bytes, h + 16);
            int start = BitConverter.ToInt32(bytes, h + 20);
            if (size == 0) continue;
            Require(start >= table + 40 * count && size > 0 && size <= bytes.Length - start);
            uint flags = BitConverter.ToUInt32(bytes, h + 36);
            if ((flags & 0x60000060u) != 0x40000040u) continue;
            string name = Encoding.ASCII.GetString(bytes, h, 8).TrimEnd('\0');
            if (name != ".rdata" && name != ".data" && name != ".rsrc") continue;
            string strings = Encoding.ASCII.GetString(bytes, start, size);
            game |= IsWaW(strings) || (name == ".rsrc" && IsWaW(Encoding.Unicode.GetString(bytes, start, size)));
            if (name == ".rsrc") continue;
            aspect |= strings.IndexOf("r_aspectRatio\0", StringComparison.OrdinalIgnoreCase) >= 0;
            int end = start + size;
            for (int i = (start + 3) & ~3; i <= end - 4; i += 4)
            {
                if (BitConverter.ToSingle(bytes, i) != Stock) continue;
                bool standard = false, wide = false;
                for (int j = Math.Max((start + 3) & ~3, i - 512); j <= Math.Min(end - 4, i + 512); j += 4)
                {
                    float neighbor = BitConverter.ToSingle(bytes, j);
                    standard |= neighbor == 4f / 3f;
                    wide |= neighbor == 16f / 10f;
                }
                if (!standard || !wide) continue;
                if (found != -1) throw new IOException("Multiple possible aspect ratios found. This test build cannot safely choose one.");
                found = i;
            }
        }
        Require(game && aspect);
        if (found < 0)
            throw new IOException("No supported 16:9 data layout found. Check for a missing backup or an unsupported game version.");
        return found;
    }

    static bool IsWaW(string text)
    {
        return text.IndexOf("CoDWaW", StringComparison.OrdinalIgnoreCase) >= 0 ||
               text.IndexOf("World at War", StringComparison.OrdinalIgnoreCase) >= 0;
    }

    sealed class Snapshot
    {
        internal byte[] Original;
        internal int Offset, Index;
        internal string CurrentHash, OriginalHash;
    }

    static Snapshot Inspect()
    {
        byte[] current = Read(Target);
        byte[] original = File.Exists(Backup) ? Read(Backup) : current;
        int offset = Locate(original);
        if (current.Length != original.Length) throw new IOException("Backup size mismatch. Check the game version.");
        string currentHash = Hash(current), originalHash = Hash(original);
        float value = BitConverter.ToSingle(current, offset);
        int index = Array.FindIndex(Choices, p => p.Ratio == value);
        if (value != Stock && index < 0) throw new IOException("Unrecognized aspect ratio. Check the game and backup.");
        if (current != original)
        {
            Buffer.BlockCopy(BitConverter.GetBytes(Stock), 0, current, offset, 4);
            if (Hash(current) != originalHash)
                throw new IOException("Game and backup differ outside the ratio. No files changed.");
        }
        return new Snapshot { Original = original, Offset = offset, Index = index,
            CurrentHash = currentHash, OriginalHash = originalHash };
    }

    internal static int Detect()
    {
        Snapshot state = Inspect();
        observed = state.CurrentHash;
        return state.Index;
    }

    internal static void Change(int expected, int selection)
    {
        if (selection < -1 || selection >= Choices.Length) throw new ArgumentOutOfRangeException("selection");
        if (Process.GetProcessesByName("CoDWaW").Length != 0)
            throw new IOException("Close World at War before making changes.");
        Snapshot state = Inspect();
        if (state.Index != expected || state.CurrentHash != observed)
            throw new IOException("The game file changed. Reopen the patcher.");
        if (selection == expected) return;
        if (!File.Exists(Backup))
        {
            if (expected != -1) throw new IOException("Missing original backup. Restore it before switching presets.");
            File.Copy(Target, Backup, false);
        }
        if (Hash(Read(Backup)) != state.OriginalHash) throw new IOException("The backup failed verification.");
        byte[] output = state.Original;
        if (selection >= 0)
            Buffer.BlockCopy(BitConverter.GetBytes(Choices[selection].Ratio), 0, output, state.Offset, 4);
        string wanted = Hash(output);
        string temp = Target + "." + Guid.NewGuid().ToString("N") + ".tmp";
        try
        {
            using (FileStream stream = new FileStream(temp, FileMode.CreateNew, FileAccess.Write))
            {
                stream.Write(output, 0, output.Length);
                stream.Flush(true);
            }
            if (Hash(Read(temp)) != wanted || Hash(Read(Target)) != state.CurrentHash ||
                Hash(Read(Backup)) != state.OriginalHash)
                throw new IOException("Files changed before replacement. Reopen the patcher.");
            File.Replace(temp, Target, null);
            if (Hash(Read(Target)) != wanted) throw new IOException("File verification failed. Keep your backup.");
            observed = wanted;
        }
        finally { if (File.Exists(temp)) File.Delete(temp); }
    }
}
