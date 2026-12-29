using System;
using System.IO;

internal static partial class Game
{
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
        return new IOException("The original backup is missing. Put " + BackupName + " (or " + Path.GetFileName(LegacyBackup) +
            ") back in this folder, or let Steam verify the game files.");
    }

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
#if GHOSTS && !GHOSTS_TEST
        if (Hash(bytes) != originalHash) Normalize(bytes);
#endif
        if (Hash(bytes) != originalHash)
            throw new IOException("The backup does not match the original game file. No changes made.");
        return bytes;
    }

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
            if (Hash(File.ReadAllBytes(temp)) != wanted)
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
                original = VerifiedOriginal(originalHash);
            }
            else
            {
                if (expected != -1) throw MissingBackup();
                original = Read(Target);
#if GHOSTS && !GHOSTS_TEST
                if (Hash(original) != originalHash) Normalize(original);
#endif
                if (Hash(original) != originalHash)
                    throw new IOException("The game file changed. Reopen the patcher.");
            }
            Stage(original, originalHash, temp => File.Move(temp, Backup));
        }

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
