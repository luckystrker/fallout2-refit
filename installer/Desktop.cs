// SPDX-License-Identifier: GPL-3.0-or-later
using System;
using System.IO;
using System.Diagnostics;
using System.Collections.Generic;
using System.Linq;
using Microsoft.Win32;
using static Refit.Pack;

namespace Refit
{
    internal static class Desktop
    {
        const string Name = "Fallout 2 Refit";
#if TEST_SETUP
        // Never touch real application entries or desktop icons in SetupChecks.
        internal static readonly string Key = @"Software\RefitTest-" + Guid.NewGuid().ToString("N");
        internal static readonly string TestLink = Path.Combine(Path.GetDirectoryName(Here), "shortcut-" + Guid.NewGuid().ToString("N") + ".lnk");
        static string Link { get { return TestLink; } }
#else
        const string Key = @"Software\Microsoft\Windows\CurrentVersion\Uninstall\Fallout2Refit";
        static string Link { get { return Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.DesktopDirectory), Name + ".lnk"); } }
#endif
        const string Site = "https://github.com/luckystrker/fallout2-refit";
        public const string Releases = Site + "/releases/latest";
        public static string Registered()
        {
            using (var k = Registry.CurrentUser.OpenSubKey(Key))
                return k == null ? null : k.GetValue("InstallLocation") as string;
        }
        public static string DefaultPath()
        {
            var folder = new FileInfo(Here).Directory;
            if (Names.Equals(folder.Name, "Recovery") && folder.Parent != null && File.Exists(Path.Combine(folder.FullName, Receipt.Note)))
            {
                var job = new Job { Root = folder.Parent.FullName };
                if (Receipt.HasRecovery(job)) return job.Root;
            }
            return Registered() ?? Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData), Name);
        }
        public static string FindGame()
        {
            var dirs = new List<string> { AppDomain.CurrentDomain.BaseDirectory };
            foreach (string sub in new [] {
                @"SOFTWARE\WOW6432Node\Microsoft\Windows\CurrentVersion\Uninstall\Steam App 38410",
                @"SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall\Steam App 38410" })
            {
                using (var k = Registry.LocalMachine.OpenSubKey(sub))
                    if (k != null) dirs.Add((k.GetValue("path") ?? k.GetValue("InstallLocation")) as string);
            }
            using (var gog = Registry.LocalMachine.OpenSubKey(@"SOFTWARE\WOW6432Node\GOG.com\Games"))
            {
                if (gog != null)
                foreach (string title in gog.GetSubKeyNames())
                using (var game = gog.OpenSubKey(title))
                    if (game != null) dirs.Add(game.GetValue("path") as string);
            }
            foreach (var drive in DriveInfo.GetDrives().Where(d => d.DriveType == DriveType.Fixed && d.IsReady))
                foreach (string where in new [] { @"Games\Fallout 2", @"Games\Fallout 2\Fallout 2", @"GOG Games\Fallout 2",
                    @"Program Files (x86)\Steam\steamapps\common\Fallout 2", @"SteamLibrary\steamapps\common\Fallout 2",
                    @"Program Files (x86)\GOG Galaxy\Games\Fallout 2", "Fallout2", "Fallout 2" })
                    dirs.Add(Path.Combine(drive.Name, where));
            foreach (string folder in dirs.Where(d => !String.IsNullOrWhiteSpace(d)))
                if (File.Exists(Path.Combine(folder, Exe)) && File.Exists(Path.Combine(folder, "sfall.dat")) &&
                   !File.Exists(Path.Combine(folder, Index))) return folder.TrimEnd('\\');
            return "";
        }
        public static void Available(Job job, Receipt receipt)
        {
            if (receipt.Portable) return;
            using (var key = Registry.CurrentUser.OpenSubKey(Key))
                if (key != null && (!Names.Equals(key.GetValue("InstallLocation") as string, job.Root) ||
                    !Names.Equals(key.GetValue("RefitId") as string, receipt.Id)))
                    throw new IOException(T("Уже зарегистрирована другая копия Refit. Выберите переносную установку.",
                        "A different copy of Refit is registered. Choose a portable installation."));
        }
        static bool SameShortcut(Job job, RegistryKey key)
        {
            if (!File.Exists(Link) || key == null || !Names.Equals(key.GetValue("InstallLocation") as string, job.Root)) return false;
            string stamp = key.GetValue("LinkSHA256") as string;
            return !String.IsNullOrEmpty(stamp) && HashFile(Link) == stamp;
        }
        // The maintenance executable is private to this copy. Never put a command in
        // Add/Remove Programs until the executable has been verified on disk.
        static string Cache(Job job)
        {
            string hash = HashFile(Here);
            string path = Path.Combine(job.Recovery, "Refit-Setup-" + hash.Substring(0, 12) + ".exe");
            CheckPath(path);
            if (!File.Exists(path)) File.Copy(Here, path, false);
            if (HashFile(path) != hash) throw new InvalidDataException(path);
            return path;
        }
        public static void Register(Job job, Receipt receipt, long size, Action<string> warn)
        {
            string cache = Cache(job);
            if (receipt.Portable) return;
            Available(job, receipt);
            using (var k = Registry.CurrentUser.CreateSubKey(Key))
            {
                k.SetValue("RefitId", receipt.Id);
                k.SetValue("InstallLocation", job.Root);
                k.SetValue("DisplayName", Name);
                k.SetValue("DisplayIcon", "\"" + cache + "\",0");
                k.SetValue("DisplayVersion", Stamp.Version);
                k.SetValue("URLInfoAbout", Site);
                k.SetValue("Publisher", "Refit");
                k.SetValue("UninstallString", "\"" + cache + "\" --remove --to \"" + job.Root + "\"");
                k.SetValue("ModifyPath", "\"" + cache + "\" --to \"" + job.Root + "\"");
                if (size != 0) k.SetValue("EstimatedSize", (int)Math.Min(size / 1024L, Int32.MaxValue), RegistryValueKind.DWord);
                if (!receipt.Desktop) return;
                if (File.Exists(Link) && !SameShortcut(job, k))
                {
                    warn(T("Существующий ярлык на рабочем столе сохранён.", "An existing desktop shortcut was left alone."));
                    return;
                }
                dynamic shell = Activator.CreateInstance(Type.GetTypeFromProgID("WScript.Shell", true));
                dynamic shortcut = shell.CreateShortcut(Link);
                shortcut.TargetPath = Path.Combine(job.Game, Exe);
                shortcut.WorkingDirectory = job.Game;
                shortcut.Description = Name;
                shortcut.IconLocation = cache + ",0";
                shortcut.Save();
                k.SetValue("LinkSHA256", HashFile(Link));
            }
        }
        public static void Unregister(Job job, Receipt receipt)
        {
            if (receipt.Portable) return;
            using (var k = Registry.CurrentUser.OpenSubKey(Key))
            {
                if (k == null || !Names.Equals(k.GetValue("RefitId") as string, receipt.Id) ||
                    !Names.Equals(k.GetValue("InstallLocation") as string, job.Root)) return;
                if (SameShortcut(job, k)) File.Delete(Link);
            }
            Registry.CurrentUser.DeleteSubKey(Key, false);
        }
        public static void Launch(Job job)
        {
            Receipt record = Receipt.Load(job);
            string game = Child(job.Game, Exe);
            if (HashFile(game) != GameId || HashFile(Child(job.Game, Library)) != record.Owned[Library])
                throw new InvalidDataException(T("Запустите восстановление Refit.", "Run Refit repair first."));
            Process.Start(new ProcessStartInfo(game) { WorkingDirectory = job.Game, UseShellExecute = false });
        }
    }
}
