using System;
using System.IO;
using System.Text;

internal static partial class Game
{
#if GHOSTS
    const string MovieTag = "COD-ULTRAWIDE-GHOSTS-MOVIES\0", MovieName = "hid.dll";
    static float movieRatio = 16f / 9f;
#else
    const string MovieTag = "COD-ULTRAWIDE-COD4-MOVIES", MovieName = "ddraw.dll";
#endif
    const int MovieSpace = 28;
    static string MoviePath { get { return Path.Combine(Folder, MovieName); } }
    internal static bool MoviesActive { get; private set; }
    internal static bool MovieFile { get; private set; }

    static byte[] EmbeddedMovieFile(int fov)
    {
        using (Stream source = typeof(Game).Assembly.GetManifestResourceStream("movies.dll"))
        using (MemoryStream copy = new MemoryStream())
        {
            source.CopyTo(copy);
            byte[] library = copy.ToArray();
            int slot = MovieSlot(library);
#if GHOSTS
            BitConverter.GetBytes(movieRatio).CopyTo(library, slot);
#endif
            PutModFov(library, slot + 4, fov);
            return library;
        }
    }

    static int MovieSlot(byte[] library)
    {
        int tag = Encoding.GetEncoding(28591).GetString(library).IndexOf(MovieTag, StringComparison.Ordinal);
        return tag < 0 ? -1 : tag + MovieSpace;
    }

    static void DetectMovies(bool steam)
    {
        FovInstalled = 0;
        MovieFile = false;
        bool present = File.Exists(MoviePath) || Directory.Exists(MoviePath);
        if (!present) { MoviesActive = !steam; return; }
        byte[] library = Directory.Exists(MoviePath) || new FileInfo(MoviePath).Length > 1048576
            ? new byte[0] : File.ReadAllBytes(MoviePath);
        int slot = MovieSlot(library);
        if (slot < 0)
        {
            if (!steam) { MoviesActive = true; return; }
            throw new IOException("Another mod is using " + MovieName + " in this folder. Move that file, then reopen the patcher.");
        }
        MovieFile = true;
        FovInstalled = ReadModFov(library, slot + 4);
        MoviesActive = !steam || Hash(library) == Hash(EmbeddedMovieFile(FovInstalled));
    }

    static void SetMovieFile(bool wanted)
    {
        DetectMovies(true);
        if (!wanted) { File.Delete(MoviePath); return; }
        int fov = FovWanted;
        if (MoviesActive && fov == FovInstalled) return;
        byte[] library = EmbeddedMovieFile(fov);
        Stage(library, Hash(library), delegate(string temp)
        {
            if (File.Exists(MoviePath)) File.Replace(temp, MoviePath, null);
            else File.Move(temp, MoviePath);
        });
        DetectMovies(true);
        if (!MoviesActive) throw new IOException("The movie file did not verify. Click Restore original and try again.");
    }
}
