// SPDX-License-Identifier: GPL-3.0-or-later
using System;
using System.IO;
using System.Diagnostics;
using System.Collections.Generic;
using System.Linq;
using System.Runtime.InteropServices;
using System.Text;
using System.Text.RegularExpressions;
using System.Security.Cryptography;
using System.Threading;
using static Refit.Pack;

namespace Refit
{
    internal static class Pack
    {
        public static bool Russian = System.Globalization.CultureInfo.CurrentUICulture.TwoLetterISOLanguageName == "ru";
        public static string T(string ru, string en) { return Russian ? ru : en; }
        public static readonly StringComparer Names = StringComparer.OrdinalIgnoreCase;
        public static readonly Encoding Latin = Encoding.GetEncoding(28591);
        public static readonly UTF8Encoding Utf = new UTF8Encoding(false, true);
        public const string Exe = "fallout2.exe", Config = "Refit.ini", Prefs = "RefitPrefs.ini";
        public const string Index = "Refit.install", Library = "ddraw.dll";
        public const string GameId = "048684F802B05859E2B160FA358BE1B99075BF31B49A312A536645581AA16B5F";
        public const string Saved = @"DATA\SAVEGAME";
        public static string Here { get { return typeof(Pack).Assembly.Location; } }
        public static string Hex(byte[] hash) { return BitConverter.ToString(hash).Replace("-", ""); }
        public static string Digest(byte[] bytes) { using (var h = SHA256.Create()) return Hex(h.ComputeHash(bytes)); }
        public static string HashFile(string path)
        {
            Plain(path);
            using (var f = File.OpenRead(path))
            using (var h = SHA256.Create()) return Hex(h.ComputeHash(f));
        }
        public static byte[] Resource(string key, string hash = null)
        {
            using (var f = typeof(Pack).Assembly.GetManifestResourceStream(key))
            using (var b = new MemoryStream())
            {
                if (f == null) throw new InvalidDataException(key);
                f.CopyTo(b);
                byte[] bytes = b.ToArray();
                if (hash != null && Digest(bytes) != hash)
                    throw new InvalidDataException(T("Повреждён установщик. Скачайте его заново.", "Damaged installer. Please download it again."));
                return bytes;
            }
        }
        public static void Plain(string path)
        {
            if ((File.GetAttributes(path) & FileAttributes.ReparsePoint) != 0)
                throw new IOException(T("Нужны локальные файлы и папки без ссылок. ", "Choose local files and folders without links. ") + path);
        }
        public static void CheckPath(string path)
        {
            for (string item = path; item != null; item = Path.GetDirectoryName(item))
            {
                try { Plain(item); }
                catch (FileNotFoundException) { }
                catch (DirectoryNotFoundException) { }
            }
        }
        [DllImport("kernel32.dll", CharSet = CharSet.Unicode, SetLastError = true)]
        static extern uint GetLongPathName(string shortPath, StringBuilder longPath, uint size);
        public static string Folder(string raw)
        {
            string s = (raw ?? "").Trim().Trim('"').Replace('/', '\\');
            if (!Regex.IsMatch(s, @"^[A-Za-z]:\\") || s.Substring(2).Contains(":") || s.Contains("\n") || s.Contains("\r"))
                throw new IOException(T("Укажите полный путь на локальном диске.", "Choose an absolute path on a local drive."));
            var d = new DirectoryInfo(Path.GetFullPath(s));
            if (d.Parent == null || new DriveInfo(d.Root.Name).DriveType == DriveType.Network)
                throw new IOException(T("Выберите подпапку на локальном диске.", "Choose a subfolder on a local drive."));
            string full = d.FullName.TrimEnd('\\');
            CheckPath(full);
            if (File.Exists(full)) throw new IOException(T("Вместо папки указан файл. ", "Expected a folder. ") + full);
            var tail = new Stack<string>();
            for (; d != null && !d.Exists; d = d.Parent) tail.Push(d.Name);
            if (d == null) throw new DriveNotFoundException(full);
            var longPath = new StringBuilder(1024);
            uint len = GetLongPathName(d.FullName, longPath, (uint)longPath.Capacity);
            if (len == 0 || len >= longPath.Capacity) throw new IOException(T("Не удалось проверить путь. ", "Cannot verify this path. ") + full);
            full = longPath.ToString();
            while (tail.Count > 0) full = Path.Combine(full, tail.Pop());
            return full.TrimEnd('\\');
        }
        public static bool Within(string item, string dir)
        {
            return Names.Equals(item, dir) || item.StartsWith(dir + "\\", StringComparison.OrdinalIgnoreCase);
        }
        public static string Child(string root, string name)
        {
            if (String.IsNullOrEmpty(name) || name.Contains(":") || name.Contains("/") || name.Contains("\t") ||
                name.Split('\\').Any(p => p == "" || p.EndsWith(".") || p.EndsWith(" ") || p.IndexOfAny(Path.GetInvalidFileNameChars()) >= 0))
                throw new InvalidDataException(name);
            string full = Path.GetFullPath(Path.Combine(root, name));
            if (!Names.Equals(full, root + "\\" + name)) throw new InvalidDataException(full);
            return full;
        }
        public static void Closed(string dir)
        {
            foreach (var process in Process.GetProcessesByName("fallout2"))
            using (process)
            {
                string path;
                try { path = process.MainModule.FileName; }
                catch (InvalidOperationException) { continue; }
                catch (System.ComponentModel.Win32Exception) { path = null; }
                if (path == null || Names.Equals(path, Path.Combine(dir, Exe)))
                    throw new IOException(T("Закройте Fallout 2 и повторите проверку.", "Close Fallout 2 and try again."));
            }
        }
        public static string Size(long bytes)
        {
            if (bytes < 1024 * 1024 * 1024L) return Math.Ceiling(bytes / 1048576d) + T(" МиБ", " MiB");
            return (bytes / 1073741824d).ToString("0.00", System.Globalization.CultureInfo.InvariantCulture) + T(" ГиБ", " GiB");
        }
        public static void Space(string root, long bytes)
        {
            if (new DriveInfo(Path.GetPathRoot(root)).AvailableFreeSpace < bytes)
                throw new IOException(T("Недостаточно места. Нужно ", "Free space needed is ") + Size(bytes));
        }
        // RP ships permanent prototypes read-only. Fallout removes writable
        // critter/item prototypes during a load, even when the bytes are correct.
        public static bool Prototype(string file)
        {
            return Within(file, @"DATA\PROTO") && Names.Equals(Path.GetExtension(file), ".pro");
        }
        public static void Protect(string path)
        {
            var attr = File.GetAttributes(path);
            if ((attr & FileAttributes.ReadOnly) == 0) File.SetAttributes(path, attr | FileAttributes.ReadOnly);
            if ((File.GetAttributes(path) & FileAttributes.ReadOnly) == 0)
                throw new IOException(T("Не удалось защитить файл игры. ", "Cannot protect this game file. ") + path);
        }
        public static bool Keep(string file)
        {
            string ext = Path.GetExtension(file);
            return Within(file, Saved) || Names.Equals(ext, ".ini") || Names.Equals(ext, ".cfg") ||
                   Names.Equals(file, @"mods\mods_order.txt") || Names.Equals(ext, ".sav") ||
                   file.StartsWith("Refit", StringComparison.OrdinalIgnoreCase);
        }
    }

    internal sealed class Job
    {
        public string Source, Root, Window = "1440x800";
        public int Language;
        public bool Saves, Desktop, Portable;
        public string Game { get { return Path.Combine(Root, "Game"); } }
        public string Recovery { get { return Path.Combine(Root, "Recovery"); } }
        public static readonly string[] Sizes = { "1280x720", "1440x800", "1600x900", "1920x1080", "2560x1440" };
        public void NormalizeRoot()
        {
            Root = Folder(Root);
            // Legacy Win32 calls in the game use ANSI paths, even on a Unicode desktop.
            if (Encoding.Default.GetString(Encoding.Default.GetBytes(Game)) != Game)
                throw new IOException(T("Игра не прочитает часть символов пути. Выберите путь латиницей.", "The game cannot read some characters in this path. Use a simple Latin name."));
            if (Root.Length > 144) throw new IOException(T("Выберите более короткий путь установки.", "Choose a shorter installation path."));
        }
        public void CheckTarget()
        {
            NormalizeRoot();
            if (Within(Root, Source) || Within(Source, Root))
                throw new IOException(T("Оригинал и копия должны лежать в разных независимых папках.", "The original and the copy need separate, non-nested folders."));
            if (!Directory.Exists(Root)) return;
            foreach (string item in Directory.EnumerateFileSystemEntries(Root))
            {
                Plain(item);
                if (Names.Equals(item, Recovery) && Directory.Exists(item) && Receipt.HasRecovery(this)) continue;
                throw new IOException(T("Папка занята. Выберите пустую папку или создайте новую.", "This folder is in use. Choose an empty or new folder."));
            }
        }
    }

    internal sealed class Plan
    {
        public readonly Job Options;
        public readonly List<string> Files = new List<string>(), Dirs = new List<string>();
        public readonly HashSet<string> ReadOnlyFiles = new HashSet<string>(Names);
        public long Total, SavedBytes;
        public int Slots;
        public long Required { get { return Total + (Options.Saves ? SavedBytes : 0) + 32 * 1024 * 1024; } }
        readonly CancellationToken cancel;
        public Plan(Job job, CancellationToken token)
        {
            Options = job;
            cancel = token;
            job.Source = Folder(job.Source);
            job.CheckTarget();
            string src = job.Source;
            Closed(src);
            foreach (string entry in new [] { Exe, Library, "ddraw.ini", "fallout2.cfg", "f2_res.ini", "f2_res.dll",
                "f2_res.dat", "sfall.dat", "master.dat", "critter.dat", @"DATA\DATA\quests.txt", @"DATA\DATA\city.txt" })
            {
                var path = Child(src, entry);
                CheckPath(path);
                if (!File.Exists(path) || new FileInfo(path).Length == 0)
                    throw new IOException(T("В исходной игре отсутствует файл ", "The source game is missing ") + entry);
            }
            if (!Directory.Exists(Path.Combine(src, "mods"))) throw new IOException(T("Не найдена папка mods.", "The mods folder is missing."));
            if (File.Exists(Path.Combine(src, Index)) || File.Exists(Path.Combine(src, Config)))
                throw new IOException(T("Выберите исходную игру без Refit.", "Choose an original game without Refit."));
            if (HashFile(Path.Combine(src, Exe)) != GameId)
                throw new IOException(T("Нужен поддерживаемый fallout2.exe версии 1.02d.", "Unsupported fallout2.exe. This release needs Fallout 2 1.02d."));
            if (FileVersionInfo.GetVersionInfo(Path.Combine(src, Library)).FileVersion != "4.5.2")
                throw new IOException(T("В исходной игре требуется sfall 4.5.2.", "The source game needs sfall 4.5.2."));
            if (!Restoration(src))
                throw new IOException(T("Не удалось подтвердить Restoration Project 2.3.3.", "Could not verify Restoration Project 2.3.3."));
            foreach (string file in Directory.EnumerateFiles(src).OrderBy(p => p, Names))
            {
                string name = Path.GetFileName(file);
                if (Regex.IsMatch(name, @"^(unins|Refit|ddraw\.dll$)", RegexOptions.IgnoreCase)) continue;
                if (Names.Equals(name, Exe) || Regex.IsMatch(name, @"\.(ini|dll|cfg|dat)$", RegexOptions.IgnoreCase))
                    Add(name);
            }
            foreach (string dir in new [] { "DATA", "mods", "Appearance" })
                if (Directory.Exists(Path.Combine(src, dir))) Walk(dir);
            Space(job.Root, Required);
        }
        static bool Restoration(string src)
        {
            foreach (string doc in new [] { "rp-readme.txt", "rp-changelog.txt" })
            {
                string path = Path.Combine(src, doc);
                if (!File.Exists(path)) continue;
                Plain(path);
                var m = Regex.Match(String.Join("\n", File.ReadLines(path, Latin).Take(4)),
                    @"(?:Restoration Project\s*-?\s*Version|Release)\s+(\d+(?:\.\d+)+)", RegexOptions.IgnoreCase);
                if (m.Success) return m.Groups[1].Value == "2.3.3";
            }
            return HashFile(Path.Combine(src, @"DATA\DATA\quests.txt")) == "F341C5BE3294734D9F43352EA5F8C182A514681EE52E8055F4A41FC7741E8052" &&
                   HashFile(Path.Combine(src, @"DATA\DATA\city.txt")) == "C2C1EA607DA344931D696904473A9C2F1531A549652A3459CB28803E7546BF93";
        }
        void Add(string name)
        {
            string file = Child(Options.Source, name);
            Plain(file);
            if (Options.Root.Length + 60 + name.Length > 248)
                throw new IOException(T("Слишком длинный путь. Сократите путь установки. ", "Choose a shorter destination. ") + name);
            var info = new FileInfo(file);
            long size = info.Length;
            if (Prototype(name) || (!Keep(name) && (info.Attributes & FileAttributes.ReadOnly) != 0))
                ReadOnlyFiles.Add(name);
            if (Within(name, Saved)) SavedBytes += size;
            else Total += size;
            Files.Add(name);
        }
        void Walk(string dir)
        {
            string path = Child(Options.Source, dir);
            Plain(path);
            Dirs.Add(dir);
            foreach (string item in Directory.EnumerateFileSystemEntries(path))
            {
                cancel.ThrowIfCancellationRequested();
                string name = Path.GetFileName(item);
                if (Names.Equals(name, ".git") || Regex.IsMatch(name, @"^(gl_refit|glrfdev)\.int$", RegexOptions.IgnoreCase)) continue;
                string child = Path.Combine(dir, name);
                Plain(item);
                if (Names.Equals(dir, Saved))
                {
                    if (!Directory.Exists(item) || !Regex.IsMatch(name, "^SLOT[0-9]+$", RegexOptions.IgnoreCase)) continue;
                    if (File.Exists(Path.Combine(item, "SAVE.DAT"))) Slots++;
                }
                if (Directory.Exists(item)) Walk(child);
                else Add(child);
            }
        }
    }
}
