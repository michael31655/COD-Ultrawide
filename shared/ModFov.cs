using System;

internal static partial class Game
{
    const int FovKeep = -1;
    static int fovAsked = FovKeep;
    internal static int FovInstalled { get; private set; }
    static int FovWanted { get { return fovAsked == FovKeep ? FovInstalled : fovAsked; } }

    static int ReadModFov(byte[] library, int position)
    {
        if (position < 0 || position > library.Length - 4) return 0;
        float number = BitConverter.ToSingle(library, position);
        return number >= Title.FovLow && number <= Title.FovHigh && number == (int)number ? (int)number : 0;
    }

    static void PutModFov(byte[] library, int position, int fov)
    {
        if (Title.FovReady) BitConverter.GetBytes((float)fov).CopyTo(library, position);
    }

    internal static void ChangeWithFov(int expected, int selection, int fov, int own)
    {
        if (fov != 0 && (fov < Title.FovLow || fov > Title.FovHigh)) throw new ArgumentOutOfRangeException("fov");
        fovAsked = fov == 0 ? FovKeep : fov == own && FovInstalled == 0 ? 0 : fov;
        try { Change(expected, selection); }
        finally { fovAsked = FovKeep; }
    }
}
