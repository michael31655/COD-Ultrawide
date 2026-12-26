// Call of Duty 4 on Steam: the ratio is one number in the EXE, but the code that draws movies is
// encrypted on disk. So Apply also adds a small mod file, ddraw.dll, that gives movies black sides.
// Restore removes it. Source is in games/COD4/movies.
using System;
using System.IO;
using System.Text;

internal static partial class Game
{
    const string MovieTag = "COD-ULTRAWIDE-COD4-MOVIES";
    static string MoviePath { get { return Path.Combine(Folder, "ddraw.dll"); } }
    // MoviesActive: this version's file is in place, or this game version has none.
    internal static bool MoviesActive { get; private set; }
    internal static bool MovieFile { get; private set; }

    static byte[] EmbeddedMovieFile()
    {
        using (Stream source = typeof(Game).Assembly.GetManifestResourceStream("movies.dll"))
        using (MemoryStream copy = new MemoryStream())
        {
            source.CopyTo(copy);
            return copy.ToArray();
        }
    }

    // Only a file carrying our tag is ever replaced or removed.
    static void DetectMovies(bool steam)
    {
        MovieFile = false;
        bool present = File.Exists(MoviePath) || Directory.Exists(MoviePath);
        if (!present) { MoviesActive = !steam; return; }
        byte[] library = Directory.Exists(MoviePath) || new FileInfo(MoviePath).Length > 1048576
            ? new byte[0] : File.ReadAllBytes(MoviePath);
        if (Encoding.GetEncoding(28591).GetString(library).IndexOf(MovieTag, StringComparison.Ordinal) < 0)
        {
            if (!steam) { MoviesActive = true; return; }
            throw new IOException("Another mod is using ddraw.dll in this folder. Move that file, then reopen the patcher.");
        }
        MovieFile = true;
        MoviesActive = !steam || Hash(library) == Hash(EmbeddedMovieFile());
    }

    static void SetMovieFile(bool wanted)
    {
        DetectMovies(true); // refuse a foreign file
        if (!wanted) { File.Delete(MoviePath); return; }
        if (MoviesActive) return;
        byte[] library = EmbeddedMovieFile();
        Stage(library, Hash(library), delegate(string temp)
        {
            if (File.Exists(MoviePath)) File.Replace(temp, MoviePath, null);
            else File.Move(temp, MoviePath);
        });
        DetectMovies(true);
        if (!MoviesActive) throw new IOException("The movie file did not verify. Click Restore original and try again.");
    }
}
