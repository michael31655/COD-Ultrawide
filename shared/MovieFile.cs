using System;
using System.IO;
using System.Text;

internal static partial class Game
{
    const string MovieTag = "COD-ULTRAWIDE-COD4-MOVIES";
    static string MoviePath { get { return Path.Combine(Folder, "ddraw.dll"); } }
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
        DetectMovies(true);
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
