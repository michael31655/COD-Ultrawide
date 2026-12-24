using System;
using System.IO;

internal static partial class Game
{
    // Use properties to avoid cross-file static initialization order dependencies.
    static string Backup { get { return Target + ".bak"; } }
    static string LegacyBackup
    {
        get
        {
#if WAW || COD4
            return Target + ".ultrawide.bak";
#else
            return Target + ".original-" + SteamBuild + ".bak";
#endif
        }
    }

    // The new path wins even if corrupt. Never fall back around a verification failure.
    static string ExistingBackup
    {
        get
        {
            return File.Exists(Backup) || Directory.Exists(Backup) || !File.Exists(LegacyBackup)
                ? Backup : LegacyBackup;
        }
    }

    internal static string BackupName { get { return Path.GetFileName(ExistingBackup); } }

    static IOException MissingBackup()
    {
        return new IOException("The original backup is missing. Put " + BackupName +
            " or " + Path.GetFileName(LegacyBackup) + " back in this folder or verify the game files in Steam.");
    }

    // Read-only menu check. Never make a backup just by opening the window.
    internal static bool CheckBackup(int current)
    {
        if (Directory.Exists(Backup) || (!File.Exists(Backup) && Directory.Exists(LegacyBackup)))
            throw new IOException("A folder is using the backup name. Move that folder before applying a patch.");
        if (!File.Exists(ExistingBackup))
        {
            if (current != -1) throw MissingBackup();
            return false;
        }
#if WAW || COD4
        // Inspect already compared the backup with the current unpatched bytes.
        string expected = observedOriginal;
#else
        string expected = Original;
#endif
        VerifiedOriginal(expected);
        return true;
    }

    static byte[] VerifiedOriginal(string originalHash)
    {
        byte[] bytes = Read(ExistingBackup);
        if (Hash(bytes) != originalHash)
            throw new IOException("The backup does not match the original game file. No changes made.");
        return bytes;
    }

    // Publish only complete, verified files. The final rename for a new backup
    // never overwrites another file, even if two patchers start at once.
    static void Stage(byte[] bytes, string wanted, Action<string> commit)
    {
        string temp = Target + "." + Guid.NewGuid().ToString("N") + ".tmp";
        bool created = false;
        try
        {
            using (FileStream stream = new FileStream(temp, FileMode.CreateNew, FileAccess.Write, FileShare.None))
            {
                created = true;
                stream.Write(bytes, 0, bytes.Length);
                stream.Flush(true);
            }
            if (Hash(Read(temp)) != wanted)
                throw new IOException("Temporary file did not pass verification. No changes made.");
            commit(temp);
            created = false;
        }
        finally { if (created) File.Delete(temp); }
    }

    static void ChangeFromBackup(int expected, string originalHash, Action<byte[]> edit, Func<bool> unchanged)
    {
        if (!File.Exists(Backup))
        {
            if (Directory.Exists(Backup) || Directory.Exists(LegacyBackup))
                throw new IOException("A folder is using the backup name. No changes made.");
            byte[] original;
            if (File.Exists(LegacyBackup))
            {
                // Verify the old backup before copying it. Never rename or overwrite it.
                original = VerifiedOriginal(originalHash);
            }
            else
            {
                if (expected != -1) throw MissingBackup();
                original = Read(Target);
                if (Hash(original) != originalHash)
                    throw new IOException("The game file changed. Reopen the patcher.");
            }
            Stage(original, originalHash, temp => File.Move(temp, Backup));
        }

        // Keep the verified backup readable but locked against writes and deletion
        // throughout replacement. Restoring also leaves that original in place.
        using (File.Open(Backup, FileMode.Open, FileAccess.Read, FileShare.Read))
        {
            byte[] output = VerifiedOriginal(originalHash);
            edit(output);
            string wanted = Hash(output);
            Stage(output, wanted, delegate(string temp)
            {
                if (!unchanged())
                    throw new IOException("The game file changed. Reopen the patcher.");
                File.Replace(temp, Target, null);
            });
            if (Hash(Read(Target)) != wanted)
                throw new IOException("Verification failed after replacement. Keep " + BackupName + ".");
        }
    }

}
