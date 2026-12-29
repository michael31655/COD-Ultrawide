using System;
using System.IO;

internal static partial class Game
{
    internal static bool MoviesActive { get; private set; }

    static byte[] FromHex(string hex)
    {
        byte[] bytes = new byte[hex.Length / 2];
        for (int i = 0; i < bytes.Length; i++) bytes[i] = Convert.ToByte(hex.Substring(2 * i, 2), 16);
        return bytes;
    }

    static bool Holds(byte[] file, int offset, byte[] wanted)
    {
        for (int i = 0; i < wanted.Length; i++)
            if (file[offset + i] != wanted[i]) return false;
        return true;
    }

    static void SetMovies(byte[] file, bool fixedShape)
    {
        foreach (string edit in MovieEdits)
        {
            string[] part = edit.Split(' ');
            FromHex(part[fixedShape ? 2 : 1]).CopyTo(file, Convert.ToInt32(part[0], 16));
        }
    }

    static bool HasMovies(byte[] file)
    {
        int stock = 0, changed = 0;
        foreach (string edit in MovieEdits)
        {
            string[] part = edit.Split(' ');
            int offset = Convert.ToInt32(part[0], 16);
            if (Holds(file, offset, FromHex(part[1]))) stock++;
            else if (Holds(file, offset, FromHex(part[2]))) changed++;
        }
        if (stock != MovieEdits.Length && changed != MovieEdits.Length)
            throw new IOException("Unknown version or incomplete patch. No changes made.");
        return changed == MovieEdits.Length;
    }
}
