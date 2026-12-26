// World at War on Steam does not start after its EXE is edited, and Advanced Warfare's EXE is
// encrypted on disk. Apply places a small mod file beside the game instead, under a name that
// ReShade does not use. Restore removes it. Source is in games/<ID>/ratio.
using System;
using System.IO;
using System.Text;

internal static partial class Game
{
#if AW
    const string RatioTag = "COD-ULTRAWIDE-AW\0\0\0\0", RatioName = "hid.dll";
#else
    const string RatioTag = "COD-ULTRAWIDE-WAW\0\0\0", RatioName = "faultrep.dll";
#endif
    static string RatioPath { get { return Path.Combine(Folder, RatioName); } }
    // The known Steam build uses the ratio file. OldPatch means its EXE still has the file edit.
    internal static bool SteamMode { get; private set; }
    internal static bool OldPatch { get; private set; }
    // The installed mod file is from another version of this patcher.
    internal static bool Outdated { get; private set; }

    static byte[] EmbeddedRatioFile()
    {
        using (Stream source = typeof(Game).Assembly.GetManifestResourceStream("ratio.dll"))
        using (MemoryStream copy = new MemoryStream())
        {
            source.CopyTo(copy);
            return copy.ToArray();
        }
    }

    static int RatioPosition(byte[] library)
    {
        int found = Encoding.GetEncoding(28591).GetString(library).IndexOf(RatioTag, StringComparison.Ordinal);
        return found < 0 || found > library.Length - RatioTag.Length - 4 ? -1 : found + RatioTag.Length;
    }

    // Only a file carrying our tag is ever replaced or removed.
    static int RatioPreset()
    {
        Outdated = false;
        if (!File.Exists(RatioPath) && !Directory.Exists(RatioPath)) return -1;
        byte[] library = Directory.Exists(RatioPath) || new FileInfo(RatioPath).Length > 1048576
            ? new byte[0] : File.ReadAllBytes(RatioPath);
        int position = RatioPosition(library);
        int index = position < 0 ? -1 : Array.FindIndex(Choices, p => p.Ratio == BitConverter.ToSingle(library, position));
        if (index < 0)
            throw new IOException("Another mod is using " + RatioName + " in this folder. Move that file, then reopen the patcher.");
        byte[] current = EmbeddedRatioFile();
        BitConverter.GetBytes(Choices[index].Ratio).CopyTo(current, RatioPosition(current));
        Outdated = Hash(library) != Hash(current);
        return index;
    }

    static void SetRatioFile(int selection)
    {
        RatioPreset(); // refuse a foreign file
        if (selection < 0) { File.Delete(RatioPath); return; }
        byte[] library = EmbeddedRatioFile();
        BitConverter.GetBytes(Choices[selection].Ratio).CopyTo(library, RatioPosition(library));
        string wanted = Hash(library);
        Stage(library, wanted, delegate(string temp)
        {
            if (File.Exists(RatioPath)) File.Replace(temp, RatioPath, null);
            else File.Move(temp, RatioPath);
        });
        if (Hash(File.ReadAllBytes(RatioPath)) != wanted)
            throw new IOException("The mod file did not verify. Click Remove mod and try again.");
    }
}
