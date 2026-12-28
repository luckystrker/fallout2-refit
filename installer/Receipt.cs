// SPDX-License-Identifier: GPL-3.0-or-later
using System;
using System.IO;
using System.Linq;
using System.Text;
using System.Text.RegularExpressions;
using System.Collections.Generic;
using static Refit.Pack;

namespace Refit
{
    // Relative paths and SHA-256 values are generated for the files we copy.
    // Saves, configuration and files added after setup are never removal candidates.
    internal sealed class Receipt
    {
        const string Format = "Fallout2Refit/1";
        public const string Note = "Refit-Recovery.txt";
        public readonly Dictionary<string,string> Owned = new Dictionary<string,string>(Names);
        public string Id = Guid.NewGuid().ToString("N"), Version = Stamp.Version;
        public bool Portable, Desktop;
        public int CompareToSetup { get { return new System.Version(Version).CompareTo(new System.Version(Stamp.Version)); } }

        // Accept the folder containing Game and Recovery, or Game itself.
        // Never guess from a DLL or from the name of a game directory alone.
        public static Receipt ForUpdate(Job job)
        {
            string root = Folder(job.Root);
            if (Names.Equals(Path.GetFileName(root), "Game") && File.Exists(Child(root, Index)))
                root = Path.GetDirectoryName(root);
            if (!File.Exists(Child(root, Path.Combine("Game", Index))))
                throw new IOException(T("Выберите установленную копию Refit с папками Game и Recovery.",
                    "Choose an installed Refit copy containing Game and Recovery."));
            job.Root = root;
            return Load(job);
        }
        public void Set(string name, string sha)
        {
            if (!Keep(name)) Owned[name] = sha;
        }
        public static bool HasRecovery(Job job)
        {
            string path = Child(job.Recovery, Note);
            CheckPath(path);
            return File.Exists(path) && File.ReadLines(path, Utf).FirstOrDefault() == Format + "\t" + job.Root.ToUpperInvariant();
        }
        public static void PrepareRecovery(Job job)
        {
            CheckPath(job.Recovery);
            if (Directory.Exists(job.Recovery) && HasRecovery(job)) return;
            Directory.CreateDirectory(job.Recovery);
            string text = Format + "\t" + job.Root.ToUpperInvariant() + "\r\n\r\n" +
                "Backups from setup and removal are stored here. Recover saves from <date>-remove\\DATA\\SAVEGAME. Keep this folder.\r\n" +
                "Здесь хранятся копии файлов после обновления и удаления. Сохранения лежат в <дата>-remove\\DATA\\SAVEGAME. Сохраните эту папку.\r\n";
            using (var writer = new StreamWriter(new FileStream(Child(job.Recovery, Note), FileMode.CreateNew), Utf)) writer.Write(text);
        }
        public byte[] Data(Job job)
        {
            var b = new StringBuilder();
            b.Append(Format + "\n" + job.Root.ToUpperInvariant() + "\n" + Id + "\n" + Version + "\n");
            b.Append(Portable ? "portable\n" : "registered\n");
            b.Append(Desktop ? "desktop\n" : "folder\n");
            foreach (var pair in Owned.OrderBy(p => p.Key, Names))
                b.Append(pair.Value + "\t" + pair.Key + "\n");
            string body = b.ToString();
            return Utf.GetBytes(Digest(Utf.GetBytes(body)) + "\n" + body);
        }
        static InvalidDataException Invalid()
        {
            return new InvalidDataException(T("Не удалось проверить опись установки. Файлы оставлены на месте.",
                "The installation record failed validation. Files were left in place."));
        }
        public static Receipt Load(Job job)
        {
            job.NormalizeRoot();
            string path = Child(job.Game, Index);
            CheckPath(path);
            if (!HasRecovery(job) || !File.Exists(path) || new FileInfo(path).Length > 64 * 1024 * 1024)
                throw Invalid();
            string raw = Utf.GetString(File.ReadAllBytes(path));
            if (raw.Length < 80 || raw[64] != '\n' || Digest(Utf.GetBytes(raw.Substring(65))) != raw.Substring(0,64))
                throw Invalid();
            string[] rows = raw.Split('\n');
            if (rows.Length < 10 || rows[1] != Format || rows[2] != job.Root.ToUpperInvariant() ||
                !Regex.IsMatch(rows[3], "^[0-9a-f]{32}$") || !Regex.IsMatch(rows[4], @"^[0-9]+\.[0-9]+\.[0-9]+$") ||
                (rows[5] != "registered" && rows[5] != "portable") || (rows[6] != "desktop" && rows[6] != "folder"))
                throw Invalid();
            if (!System.Version.TryParse(rows[4], out _)) throw Invalid();
            var r = new Receipt { Id = rows[3], Version = rows[4], Portable = rows[5] == "portable", Desktop = rows[6] == "desktop" };
            for (int i = 7; i < rows.Length-1; i++)
            {
                string line = rows[i];
                if (line.Length <= 65 || line[64] != '\t' || !Regex.IsMatch(line.Substring(0,64), "^[0-9A-F]{64}$")) throw Invalid();
                string file = line.Substring(65);
                Child(job.Game, file);
                if (Keep(file) || r.Owned.ContainsKey(file)) throw Invalid();
                r.Owned.Add(file, line.Substring(0,64));
            }
            if (!r.Owned.ContainsKey(Exe) || r.Owned[Exe] != GameId || !r.Owned.ContainsKey(Library))
                throw Invalid();
            return r;
        }
    }
}
