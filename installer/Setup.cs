// SPDX-License-Identifier: GPL-3.0-or-later
using System;
using System.IO;
using System.Linq;
using System.Collections.Generic;
using System.Threading;
using System.Threading.Tasks;
using System.Security.Cryptography;
using System.Diagnostics;
using static Refit.Pack;

namespace Refit
{
    internal sealed class Setup
    {
        readonly Job job;
        readonly CancellationToken cancel;
        readonly Action<int,string,bool> notify;
        readonly Stopwatch elapsed = Stopwatch.StartNew();
        readonly object progressLock = new object();
        int lastProgress;
        readonly List<string> warnings = new List<string>();
        public string Backup { get; private set; }
        public string Warnings { get { return String.Join("\n", warnings); } }

        public Setup(Job options, CancellationToken token, Action<int,string,bool> progress)
        {
            job = options;
            cancel = token;
            notify = progress;
        }
        void Warn(string text) { warnings.Add(text); }
        void Report(int percent, string detail, bool canCancel = false, bool force = false)
        {
            if (canCancel) cancel.ThrowIfCancellationRequested();
            lock (progressLock)
            {
                if (force || elapsed.ElapsedMilliseconds >= 95)
                {
                    lastProgress = Math.Max(lastProgress,percent);
                    notify(lastProgress, detail, canCancel);
                    elapsed.Restart();
                }
            }
        }
        void Integration(Receipt r, long size)
        {
            try { Desktop.Register(job, r, size, Warn); }
            catch (Exception ex)
            {
                Warn(T("Игра доступна из папки Game. Не удалось настроить запуск из Windows. ",
                       "The game is playable from Game. Windows integration was incomplete. ") + ex.Message);
            }
        }
        void Batch(int count, Action<int> work)
        {
            try
            {
                Parallel.For(0, count, new ParallelOptions { CancellationToken = cancel, MaxDegreeOfParallelism = 4 }, work);
            }
            catch (AggregateException ex)
            {
                cancel.ThrowIfCancellationRequested();
                throw new IOException(ex.Flatten().InnerExceptions[0].Message, ex);
            }
        }
        string Copy(string from, string to, Action<int> advance)
        {
            Plain(from);
            var buffer = new byte[(int)Math.Max(1, Math.Min(new FileInfo(from).Length, 256 * 1024))];
            using (var sha = SHA256.Create())
            using (var source = new FileStream(from, FileMode.Open, FileAccess.Read, FileShare.Read, 16384, FileOptions.SequentialScan))
            using (var dest = new FileStream(to, FileMode.CreateNew, FileAccess.Write, FileShare.None, 16384, FileOptions.SequentialScan))
            {
                int n;
                while ((n = source.Read(buffer, 0, buffer.Length)) > 0)
                {
                    cancel.ThrowIfCancellationRequested();
                    sha.TransformBlock(buffer, 0, n, null, 0);
                    dest.Write(buffer, 0, n);
                    advance(n);
                }
                sha.TransformFinalBlock(buffer, 0, 0);
                return Hex(sha.Hash);
            }
        }
        // Only ever used for a private scratch directory created by this run.
        static void Discard(string root, string stage)
        {
            if (!Names.Equals(Path.GetDirectoryName(stage), root) || !Path.GetFileName(stage).StartsWith(".new-"))
                throw new InvalidOperationException(stage);
            CheckPath(stage);
            DeleteStage(stage);
        }
        static void DeleteOwned(string file)
        {
            Plain(file);
            var attr = File.GetAttributes(file);
            if ((attr & FileAttributes.ReadOnly) != 0) File.SetAttributes(file, attr & ~FileAttributes.ReadOnly);
            try { File.Delete(file); }
            catch
            {
                if (File.Exists(file) && (attr & FileAttributes.ReadOnly) != 0) File.SetAttributes(file, attr);
                throw;
            }
        }
        static void DeleteStage(string dir)
        {
            Plain(dir);
            foreach (string p in Directory.EnumerateFileSystemEntries(dir))
            {
                Plain(p);
                if (Directory.Exists(p)) DeleteStage(p);
                else DeleteOwned(p);
            }
            Directory.Delete(dir);
        }
        static void WriteNew(string file, byte[] data)
        {
            using (var stream = new FileStream(file, FileMode.CreateNew, FileAccess.Write, FileShare.None))
                stream.Write(data, 0, data.Length);
            if (HashFile(file) != Digest(data)) throw new InvalidDataException(file);
        }
        public void Install(Plan plan)
        {
            if (plan.Options != job) throw new InvalidOperationException();
            var receipt = new Receipt { Desktop = job.Desktop && !job.Portable, Portable = job.Portable };
            job.CheckTarget();
            Desktop.Available(job, receipt);
            Closed(job.Source);
            Space(job.Root, plan.Required);
            Report(0, T("Подготовка копии", "Preparing the copy"), true, true);
            Directory.CreateDirectory(job.Root);
            CheckPath(job.Root);
            string stage = Child(job.Root, ".new-" + receipt.Id);
            if (Directory.Exists(stage)) throw new IOException(stage);
            Directory.CreateDirectory(stage);
            bool ready = false;
            try
            {
                foreach (string dir in plan.Dirs)
                {
                    if (!job.Saves && Within(dir, Saved)) continue;
                    Directory.CreateDirectory(Child(stage, dir));
                }
                Directory.CreateDirectory(Child(stage, Saved));
                long done = 0, total = Math.Max(1, plan.Total + (job.Saves ? plan.SavedBytes : 0));
                var check = new Dictionary<string,string>(Names);
                string[] names = plan.Files.Where(n => job.Saves || !Within(n, Saved)).ToArray();
                var hashes = new string[names.Length];
                Batch(names.Length, i => {
                    string name = names[i];
                    string src = Child(job.Source, name), dest = Child(stage, name);
                    hashes[i] = Copy(src, dest, bytes => {
                        long copied = Interlocked.Add(ref done, bytes);
                        Report((int)Math.Min(70, copied * 70 / total), name, true);
                    });
                    if (Within(name, Saved)) File.SetLastWriteTimeUtc(dest, File.GetLastWriteTimeUtc(src));
                    if (plan.ReadOnlyFiles.Contains(name)) Protect(dest);
                });
                for (int i = 0; i < names.Length; i++)
                {
                    receipt.Set(names[i], hashes[i]);
                    check[names[i]] = hashes[i];
                }
                if (receipt.Owned[Exe] != GameId) throw new IOException(Exe);
                Report(71, T("Настройка игры", "Configuring the game"), true, true);
                foreach (var pair in Settings.Build(stage, job, true))
                {
                    string path = Child(stage, pair.Key);
                    if (check.ContainsKey(pair.Key)) DeleteOwned(path);
                    WriteNew(path, pair.Value);
                    check[pair.Key] = Digest(pair.Value);
                    receipt.Set(pair.Key, check[pair.Key]);
                }
                int index = 0;
                var verify = check.ToArray();
                Batch(verify.Length, i => {
                    var pair = verify[i];
                    Report(72 + (25 * Interlocked.Increment(ref index) / verify.Length), T("Проверка   ", "Verifying   ") + pair.Key, true);
                    string path = Child(stage, pair.Key);
                    if (HashFile(path) != pair.Value) throw new InvalidDataException(pair.Key);
                    if (Prototype(pair.Key) && (File.GetAttributes(path) & FileAttributes.ReadOnly) == 0)
                        throw new InvalidDataException(pair.Key);
                });
                WriteNew(Child(stage, Index), receipt.Data(job));
                Report(98, T("Сохранение настроек", "Saving settings"), false, true);
                cancel.ThrowIfCancellationRequested();
                Receipt.PrepareRecovery(job);
                Directory.Move(stage, job.Game);
                ready = true;
                Integration(receipt, done);
                Report(100, T("Готово", "Ready"), false, true);
            }
            finally
            {
                if (!ready && Directory.Exists(stage)) Discard(job.Root, stage);
            }
        }
        string RecoveryDir(string action)
        {
            return Child(job.Recovery, DateTime.Now.ToString("yyyyMMdd-HHmmss-fff") + "-" + action);
        }
        Receipt CheckCopy(bool update)
        {
            Receipt r = update ? Receipt.ForUpdate(job) : Receipt.Load(job);
            if (r.CompareToSetup > 0)
                throw new InvalidOperationException(T("В этой папке уже стоит более новая версия.", "A newer version is already installed."));
            if (!update && r.CompareToSetup < 0)
                throw new InvalidOperationException(T("Для перехода на новую версию выберите «Обновить Refit» или --update.",
                    "Choose Update Refit or use --update to upgrade an older version."));
            Desktop.Available(job, r);
            Closed(job.Game);
            if (HashFile(Child(job.Game, Exe)) != GameId) throw new InvalidDataException(Exe);
            return r;
        }

        public bool Update()
        {
            Report(0, T("Проверка версии Refit", "Checking Refit version"), false, true);
            Receipt r = CheckCopy(true);
            if (r.CompareToSetup == 0) return false;

            // Both versions use the same profile format. Do not regenerate any
            // INI, mod list or save metadata when installing the new engine.
            Report(5, T("Подготовка обновления", "Preparing the update"), false, true);
            Apply(r, new Dictionary<string,byte[]>(Names) { { Library, Resource("engine", Stamp.Library) } }, "update");
            return true;
        }

        public void Repair()
        {
            Receipt r = CheckCopy(false);
            Report(5, T("Проверка настроек", "Checking settings"), false, true);
            foreach (var pair in r.Owned.Where(p => Prototype(p.Key)))
            {
                string file = Child(job.Game, pair.Key);
                CheckPath(file);
                if (!File.Exists(file))
                    throw new IOException(T("Отсутствует файл исходной игры. Установите свежую копию. ",
                        "A base game file is missing. Install a fresh copy. ") + pair.Key);
                if ((File.GetAttributes(file) & FileAttributes.ReadOnly) == 0 && HashFile(file) == pair.Value) Protect(file);
            }
            Apply(r, Settings.Build(job.Game, job, false), "repair");
        }

        void Apply(Receipt r, Dictionary<string,byte[]> changes, string operation)
        {
            r.Version = Stamp.Version;
            r.Set(Library, Stamp.Library);
            changes[Index] = r.Data(job);
            var replace = new List<string>();
            foreach (var pair in changes.OrderBy(p => p.Key == Index ? 1 : 0))
            {
                string path = Child(job.Game, pair.Key);
                CheckPath(path);
                if (File.Exists(path) && HashFile(path) == Digest(pair.Value)) continue;
                if (File.Exists(path) && (File.GetAttributes(path) & FileAttributes.ReadOnly) != 0)
                    throw new IOException(T("Файл только для чтения. ", "Read-only file. ") + path);
                replace.Add(pair.Key);
            }
            if (replace.Count > 0) Replace(replace, changes, operation);
            Integration(r, 0);
            Report(100, T("Готово", "Ready"), false, true);
        }
        void Replace(List<string> replace, Dictionary<string,byte[]> changes, string operation)
        {
            Space(job.Root, 16 * 1024 * 1024L);
            Backup = RecoveryDir(operation);
            if (Directory.Exists(Backup)) throw new IOException(Backup);
            string temp = Child(Backup, "next");
            string prev = Child(Backup, "before");
            foreach (string name in replace)
            {
                Directory.CreateDirectory(Path.GetDirectoryName(Child(temp, name)));
                Directory.CreateDirectory(Path.GetDirectoryName(Child(prev, name)));
                WriteNew(Child(temp, name), changes[name]);
            }
            var done = new Stack<string>();
            try
            {
                foreach (string name in replace)
                {
                    Report(10 + done.Count * 85 / replace.Count, name, false, true);
                    string next = Child(temp, name), dest = Child(job.Game, name);
                    if (File.Exists(dest)) File.Replace(next, dest, Child(prev, name));
                    else File.Move(next, dest);
                    done.Push(name);
                    if (HashFile(dest) != Digest(changes[name])) throw new InvalidDataException(dest);
                }
            }
            catch
            {
                var failed = new List<string>();
                foreach (string name in done)
                {
                    try
                    {
                        string old = Child(prev, name), dest = Child(job.Game, name);
                        if (File.Exists(old)) File.Replace(old, dest, Child(temp, name));
                        else File.Move(dest, Child(temp, name));
                    }
                    catch { failed.Add(name); }
                }
                if (failed.Count != 0)
                    throw new IOException(T("Часть файлов нужно вернуть из ", "Some files need restoring from ") + prev + "\n" + String.Join(", ", failed));
                throw;
            }
        }
        static void CheckTree(string dir)
        {
            Plain(dir);
            foreach (string file in Directory.EnumerateFileSystemEntries(dir))
            {
                Plain(file);
                if (Directory.Exists(file)) CheckTree(file);
            }
        }
        // First move everything to recovery on this volume. Only matching original
        // bytes in the receipt may be discarded. Unknown, changed or locked files stay.
        public void Remove()
        {
            Receipt r = Receipt.Load(job);
            Closed(job.Game);
            Report(1, T("Проверка копии", "Checking the copy"), false, true);
            CheckTree(job.Game);
            Backup = RecoveryDir("remove");
            Directory.Move(job.Game, Backup);
            int index = 0, locked = 0;
            var parents = new HashSet<string>(Names);
            foreach (var pair in r.Owned)
            {
                Report(3 + (++index * 93 / r.Owned.Count), pair.Key);
                string path = Child(Backup, pair.Key);
                try
                {
                    if (!File.Exists(path) || Keep(pair.Key)) continue;
                    if (HashFile(path) == pair.Value)
                    {
                        DeleteOwned(path);
                        for (string d = Path.GetDirectoryName(path); !Names.Equals(d, Backup); d = Path.GetDirectoryName(d))
                            parents.Add(d);
                    }
                }
                catch (IOException) { locked++; }
                catch (UnauthorizedAccessException) { locked++; }
            }
            foreach (string dir in parents.OrderByDescending(p => p.Length))
            {
                try { if (!Directory.EnumerateFileSystemEntries(dir).Any()) Directory.Delete(dir); }
                catch (IOException) { }
                catch (UnauthorizedAccessException) { }
            }
            if (locked != 0) Warn(T("В резервной копии остались файлы, занятые другой программой.", "Files in use remain in the backup."));
            try { Desktop.Unregister(job, r); }
            catch (Exception ex) { Warn(T("Не удалось удалить ярлык или запись Windows. ", "Windows integration cleanup was incomplete. ") + ex.Message); }
            Report(100, T("Готово", "Ready"), false, true);
        }
    }
}
