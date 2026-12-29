using System;
using System.IO;

internal static partial class Game
{
    internal const int FovMinimum = 65, FovMaximum = 105;

    static byte[] FovBytes(string text, int fov)
    {
        return text == "FOV" ? BitConverter.GetBytes((float)fov) : FromHex(text);
    }

    static void SetFov(byte[] file, int fov)
    {
        if (fov != 0 && (fov < FovMinimum || fov > FovMaximum))
            throw new ArgumentOutOfRangeException("fov");
        foreach (string edit in FovEdits)
        {
            string[] part = edit.Split(' ');
            FovBytes(part[fov == 0 ? 1 : 2], fov).CopyTo(file, Convert.ToInt32(part[0], 16));
        }
    }

    static bool HoldsFov(byte[] file, int fov)
    {
        foreach (string edit in FovEdits)
        {
            string[] part = edit.Split(' ');
            if (!Holds(file, Convert.ToInt32(part[0], 16), FovBytes(part[fov == 0 ? 1 : 2], fov))) return false;
        }
        return true;
    }

    static int ReadFov(byte[] file)
    {
        if (HoldsFov(file, 0)) return 0;
        for (int fov = FovMinimum; fov <= FovMaximum; fov++)
            if (HoldsFov(file, fov)) return fov;
        throw new IOException("Unknown version or incomplete patch. No changes made.");
    }
}
