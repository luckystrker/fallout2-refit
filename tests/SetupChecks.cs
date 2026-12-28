// SPDX-License-Identifier: GPL-3.0-or-later
// Compiled only with -TestBuild. No test entry points are in the public EXE.
using System;
using System.IO;
using System.Drawing;
using System.Drawing.Imaging;
using System.Linq;
using System.Threading;
using System.Windows.Forms;
using Microsoft.Win32;
using static Refit.Pack;

namespace Refit
{
    internal sealed partial class Wizard
    {
        protected override bool ShowWithoutActivation { get { return true; } }
        public int CapturePages(Plan source, string output, string prefix)
        {
            ShowInTaskbar = false;
            Opacity = 0;
            Show();
            plan = source;
            record = new Receipt();
            result = @"D:\Fallout 2 Refit\Recovery\20261227-120000-remove";
            string[] views = Enum.GetNames(typeof(Page)).Concat(new [] { "UpdateReady", "Newer", "Updating", "Updated" }).ToArray();
            foreach (string view in views)
            {
                updating = view == "Updating" || view == "Updated";
                record.Version = view == "Newer" ? "999.0.0" : view == "UpdateReady" || updating ? "0.1.0" : Stamp.Version;
                Navigate(view == "UpdateReady" || view == "Newer" ? Page.Manage :
                    view == "Updating" ? Page.Busy : view == "Updated" ? Page.Finished : (Page)Enum.Parse(typeof(Page),view));
                if (view == "UpdateReady" && !((Control)AcceptButton).Text.Contains(Stamp.Version))
                    throw new Exception("Missing upgrade action");
                if (view == "Newer" && !((Control)AcceptButton).Text.Contains("GitHub"))
                    throw new Exception("A downgrade must not be offered");
                if (page == Page.Busy)
                {
                    percent = 68;
                    number.Text = "68 %";
                    status.Text = updating ? Library : @"DATA\TEXT\ENGLISH\GAME\PRO_ITEM.MSG";
                }
                using (var b = new Bitmap(Width, Height))
                {
                    DrawToBitmap(b, new Rectangle(0,0,b.Width,b.Height));
                    var rect = new Rectangle((Width-ClientSize.Width)/2, Height-ClientSize.Height-(Width-ClientSize.Width)/2,ClientSize.Width,ClientSize.Height);
                    using (var client = b.Clone(rect, PixelFormat.Format24bppRgb))
                    {
                        int lit = 0;
                        for (int y = 0; y < client.Height; y+=2)
                        for (int x = client.Width/2; x < client.Width; x+=2)
                            if (client.GetPixel(x,y).R > 135) lit++;
                        if (lit < 400) throw new Exception("Blank controls");
                        client.Save(Path.Combine(output,prefix + "-" + view + ".png"), ImageFormat.Png);
                    }
                }
                foreach (Control c in Controls)
                {
                    if (!ClientRectangle.Contains(c.Bounds)) throw new Exception(c.Text + " is outside the window");
                    if (c is Label)
                    {
                        Size need = TextRenderer.MeasureText(c.Text, c.Font, new Size(c.Width,4096),
                            TextFormatFlags.NoPrefix | TextFormatFlags.WordBreak | TextFormatFlags.TextBoxControl);
                        if (need.Height > c.Height + 2)
                            throw new Exception(prefix + " " + view + " clipped " + c.Text + " needs " + need.Height + " vs " + c.Height);
                    }
                    if (c is Switch || c is KeyButton)
                    {
                        int width = c.Width - (c is Switch ? c.Height : c is Choice ? c.Height : 4);
                        if (TextRenderer.MeasureText(c.Text,c.Font).Width > width)
                            throw new Exception(prefix + " clipped " + c.Text);
                    }
                }
            }
            return views.Length;
        }

        public void CheckRoute(string game)
        {
            ShowInTaskbar = false;
            Opacity = 0;
            Show();
            Controls.OfType<KeyButton>().Single(b => b.Text == T("Обновить Refit","Update Refit")).PerformClick();
            if (page != Page.Existing) throw new Exception("Missing update path");
            Controls.OfType<Well>().Single().Edit.Text = game;
            ((KeyButton)AcceptButton).PerformClick();
            if (page != Page.Manage || record.CompareToSetup >= 0 || !Names.Equals(job.Game,game))
                throw new Exception("Cannot find existing portable copy");
        }

        public void ConfirmUpdate()
        {
            ((KeyButton)AcceptButton).PerformClick();
            var timer = System.Diagnostics.Stopwatch.StartNew();
            while (busy && timer.ElapsedMilliseconds < 30000)
            {
                Application.DoEvents();
                Thread.Sleep(10);
            }
            if (busy || page != Page.Finished || !updating || repaired || !Directory.Exists(result) || warning.Length != 0)
                throw new Exception("Update wizard did not finish normally");
        }
    }

    internal static class SetupChecks
    {
        static int checks;
        static void Require(bool ok, string what)
        {
            checks++;
            if (!ok) throw new Exception(what);
        }
        static void Refuse(Action work, string what)
        {
            try { work(); }
            catch (IOException) { checks++; return; }
            catch (InvalidDataException) { checks++; return; }
            catch (OperationCanceledException) { checks++; return; }
            catch (InvalidOperationException) { checks++; return; }
            throw new Exception(what);
        }
        static void Test(string source, string temp, string outDir)
        {
            var job = new Job { Source = source, Root = temp, Portable = true, Language = 2 };
            var none = CancellationToken.None;
            var plan = new Plan(job, none);
            Require(plan.Total > 0 && plan.Dirs.Count > 0 && plan.Files.Count > 0, "copy plan");
            var protos = plan.Files.Where(Prototype).ToArray();
            Require(protos.Length != 0 && protos.All(plan.ReadOnlyFiles.Contains), "RP prototypes must be protected");
            Require(!Prototype(@"DATA\SAVEGAME\SLOT01\proto\critters\00000029.pro"), "save-local prototypes");
            Require(!plan.Files.Any(f => Names.Equals(f,Library)), "original DLL is excluded");
            Require(!plan.Files.Any(f => f.StartsWith("Refit", StringComparison.OrdinalIgnoreCase)), "private INI not copied");
            Require(Digest(Resource("engine")) == Stamp.Library && Digest(Resource("settings")) == Stamp.Settings, "resources");
            Require(!Keep(@"DATA\file.dat") && Keep(@"DATA\SaveGame\SLOT02\save.dat") && Keep("foo.cfg"), "recoverable data");
            foreach (var bad in new [] { @"..\other", @"dir\..\file", @"sub\.", @"dir.\file", @"file:data", @"C:\raw", @"\root", "a//b", "" })
                Refuse(() => Child(job.Root,bad), "allowed " + bad);
            Refuse(() => new Job { Root=source,Source=job.Source }.CheckTarget(),"overlap");
            Refuse(() => new Job { Root=Path.Combine(source,"Refit"),Source=job.Source }.CheckTarget(),"nested");
            Refuse(() => new Job { Root=Path.GetDirectoryName(source),Source=job.Source }.CheckTarget(),"parent");
            var r = new Receipt { Portable = true };
            r.Set(Exe,GameId);
            r.Set(Library,Stamp.Library);
            r.Set(@"DATA\savegame\slot09\save.dat", GameId);
            r.Set("fallout2.cfg",GameId);
            Require(r.Owned.Count == 2,"must not claim ownership of saves or configuration");
            var stop = new CancellationTokenSource();
            var cancel = new Setup(job,stop.Token,(p,t,allow) => { if (allow) stop.Cancel(); });
            Refuse(() => cancel.Install(plan),"cancel");
            Require(!Directory.EnumerateFileSystemEntries(job.Root).Any(),"scratch not discarded");
            string sentinel = Path.Combine(job.Root,"foreign");
            File.WriteAllText(sentinel, "keep");
            Refuse(job.CheckTarget,"occupied");
            Require(File.ReadAllText(sentinel) == "keep", "foreign file changed");
            Receipt.PrepareRecovery(job);
            Directory.CreateDirectory(job.Game);
            string record = Child(job.Game, Index);
            File.WriteAllBytes(record, r.Data(job));
            Require(Receipt.Load(job).Owned.Count == 2,"receipt round trip");
            File.AppendAllText(record,"extra");
            Refuse(() => Receipt.Load(job),"tampered manifest");
            File.WriteAllBytes(record, r.Data(job));
            foreach (string name in new [] { Exe,"fallout2.cfg","ddraw.ini","f2_res.ini" })
                File.Copy(Child(job.Source,name), Child(job.Game,name));
            Directory.CreateDirectory(Child(job.Game,"mods"));
            File.WriteAllText(Child(job.Game,@"mods\mods_order.txt"), "foo.dat\r\n  REFIT.dat ; foo\r\nInventoryFilter.Dat\nbar.dat");
            var settings = Settings.Build(job.Game,job,true);
            Require(Latin.GetString(settings[@"mods\mods_order.txt"]) == "foo.dat\r\nbar.dat", "mod order");
            Require(Latin.GetString(settings[Prefs]).Contains("InterfaceLanguage=2"), "English setting");
            Require(!Settings.Build(job.Game,job,false).ContainsKey(Prefs),"repair preserves preference file");
            string prefs = Child(job.Game,Prefs);
            File.WriteAllText(prefs,"untouched");
            string draw = Child(job.Game,"ddraw.ini");
            File.AppendAllText(draw,"\r\n; " + Latin.GetString(new byte[] { 255, 222, 193, 181 }), Latin);
            string before = HashFile(draw);
            int count = 0;
            var fail = new Setup(job,none,(p,t,allow) => { if (p >= 10 && ++count == 4) throw new IOException("interrupted"); });
            Refuse(() => fail.Repair(),"interrupted repair");
            Require(count == 4 && HashFile(draw) == before && File.ReadAllText(prefs) == "untouched", "rollback");
            string testProto = Child(job.Game, protos[0]);
            Directory.CreateDirectory(Path.GetDirectoryName(testProto));
            File.WriteAllText(testProto, "test prototype");
            r.Set(protos[0], HashFile(testProto));
            File.WriteAllBytes(record, r.Data(job));
            var repair = new Setup(job,none,(a,b,c) => {});
            repair.Repair();
            Require(new FileInfo(testProto).IsReadOnly, "repair must restore the read-only flag");
            Require(HashFile(Child(job.Game,Library)) == Stamp.Library, "restore missing library");
            Require(File.ReadAllText(prefs) == "untouched", "repair modified personal settings");
            Require(File.ReadAllBytes(draw).Contains((byte)255), "localized comment");
            var again = new Setup(job,none,(a,b,c) => {});
            again.Repair();
            Require(again.Backup == null, "repair should be idempotent");
            CheckUpdate(job);
            CheckIntegration(job);
            int views = 0;
            var o = new Job { Source=@"C:\Games\Fallout 2",Root=@"D:\Fallout 2 Refit",Desktop=true };
            foreach (bool ru in new [] { true,false })
            foreach (double s in new [] { 1.0, 1.25, 1.5, 0.86 })
            {
                Russian = ru;
                using (var w = new Wizard(o,false,s))
                    views += w.CapturePages(plan,outDir,(ru ? "RU" : "EN") + (int)Math.Round(s * 100));
            }
            Console.WriteLine("Setup checks passed: " + checks + " and " + views + " wizard views (2 languages, 4 sizes).");
        }
        static void CheckUpdate(Job job)
        {
            var none = CancellationToken.None;
            var old = Receipt.Load(job);
            string dll = Child(job.Game, Library), manifest = Child(job.Game, Index);
            string prefs = Child(job.Game, Prefs), config = Child(job.Game, Config);
            string order = Child(job.Game, @"mods\mods_order.txt");
            string saves = Child(job.Game, @"DATA\SAVEGAME\SLOT501");
            Directory.CreateDirectory(saves);
            var save = Path.Combine(saves, "SAVE.DAT");
            File.WriteAllText(save, "current save");
            string history = Child(job.Game, "RefitRecords.ini");
            File.WriteAllText(history, "[Records]\r\nRun=19");
            File.AppendAllText(config, "\r\n;custom user choice\r\n");
            File.AppendAllText(order, "\r\nThirdParty.dat");
            string[] preserved = { prefs, config, order, save, history, Child(job.Game, "ddraw.ini"), Child(job.Game, "f2_res.ini") };
            string[] original = preserved.Select(HashFile).ToArray();
            old.Version = "0.1.0";
            File.WriteAllText(dll, "old engine");
            old.Set(Library, HashFile(dll));
            File.WriteAllBytes(manifest, old.Data(job));
            string previous = HashFile(manifest);
            var game = new Job { Root = job.Game };
            Require(Receipt.ForUpdate(game).Id == old.Id && Names.Equals(job.Root, game.Root), "accept Game subfolder");
            using (var form = new Wizard(new Job { Root = job.Root + "-empty", Source = "" }, false))
                form.CheckRoute(job.Game);
            Require(HashFile(manifest) == previous, "preview must not update without confirmation");
            Refuse(() => Receipt.ForUpdate(new Job { Root = job.Source }), "original game is not a Refit copy");
            Func<Setup> fresh = () => new Setup(job, none, (a,b,c) => {});
            Refuse(() => fresh().Repair(), "no implicit upgrade through repair");
            bool replaced = false;
            var broken = new Setup(job,none,(pct,detail,allow) => {
                if (detail == Index)
                {
                    replaced = HashFile(dll) == Stamp.Library;
                    throw new IOException("before writing new version");
                }
            });
            Refuse(() => broken.Update(), "failed upgrade");
            Require(replaced && HashFile(manifest) == previous && HashFile(dll) == old.Owned[Library], "upgrade rollback");
            using (var form = new Wizard(new Job { Root = job.Root + "-empty", Source = "" }, false))
            {
                form.CheckRoute(job.Game);
                form.ConfirmUpdate();
            }
            var current = Receipt.Load(job);
            Require(current.Id == old.Id && current.Portable && current.Version == Stamp.Version, "keep ID and type");
            Require(HashFile(dll) == Stamp.Library && current.Owned[Library] == Stamp.Library, "installed and recorded payload");
            string backup = Directory.GetDirectories(job.Recovery, "*-update").Single(d => File.Exists(Path.Combine(d,"before",Index)));
            Require(HashFile(Path.Combine(backup,"before",Library)) == old.Owned[Library] &&
                HashFile(Path.Combine(backup,"before",Index)) == previous,"backup previous installed version");
            Require(original.SequenceEqual(preserved.Select(HashFile)), "keep player files and mod list");
            var again = fresh();
            Require(!again.Update() && again.Backup == null, "same version update is a no-op");
            current.Version = "999.0.0";
            File.WriteAllBytes(manifest, current.Data(job));
            string future = HashFile(manifest);
            Refuse(() => fresh().Update(), "downgrade");
            Refuse(() => fresh().Repair(), "downgrade through repair");
            Require(HashFile(manifest) == future && HashFile(dll) == Stamp.Library, "newer version untouched");
            current.Version = Stamp.Version;
            File.WriteAllBytes(manifest, current.Data(job));
        }
        static void CheckIntegration(Job job)
        {
            // Redirect to a fresh test key and a shortcut next to the test executable.
            if (!Desktop.Key.StartsWith(@"Software\RefitTest-") || !Within(Desktop.TestLink,Path.GetDirectoryName(Here)))
                throw new InvalidOperationException("Expected a test-only integration target");
            var record = new Receipt { Desktop = true };
            var other = new Receipt { Desktop = true };
            try
            {
                Require(Desktop.Registered() == null && !File.Exists(Desktop.TestLink), "private test locations");
                Desktop.Register(job,record,2000000, message => { throw new Exception(message); });
                Require(Names.Equals(Desktop.Registered(),job.Root), "registered location");
                Require(File.Exists(Desktop.TestLink), "missing test shortcut");
                using (var k = Registry.CurrentUser.OpenSubKey(Desktop.Key))
                {
                    string command = k.GetValue("UninstallString") as string;
                    Require(command.StartsWith("\""+job.Recovery+"\\") && command.EndsWith("--remove --to \""+job.Root+"\""), "quoted removal command");
                    Require((string)k.GetValue("DisplayVersion") == Stamp.Version, "installed version");
                }
                dynamic shell = Activator.CreateInstance(Type.GetTypeFromProgID("WScript.Shell",true));
                dynamic shortcut = shell.CreateShortcut(Desktop.TestLink);
                Require(Names.Equals((string)shortcut.TargetPath,Child(job.Game,Exe)), "shortcut target");
                Require(Names.Equals((string)shortcut.WorkingDirectory, job.Game), "shortcut working directory");
                // Use the private test key to verify registered installs keep their
                // identity, size and shortcut as the maintenance executable changes.
                record.Version = "0.1.0";
                record.Set(Exe, GameId);
                File.WriteAllText(Child(job.Game, Library), "old release");
                record.Set(Library, HashFile(Child(job.Game, Library)));
                File.WriteAllBytes(Child(job.Game,Index), record.Data(job));
                using (var k = Registry.CurrentUser.OpenSubKey(Desktop.Key,true))
                {
                    k.SetValue("DisplayVersion",record.Version);
                    k.SetValue("ModifyPath","old installer");
                }
                var installer = new Setup(job,CancellationToken.None,(a,b,c) => {});
                Require(installer.Update() && installer.Warnings.Length == 0, "registered update");
                using (var k = Registry.CurrentUser.OpenSubKey(Desktop.Key))
                {
                    Require((string)k.GetValue("RefitId") == record.Id && (string)k.GetValue("DisplayVersion") == Stamp.Version,
                        "update the registered version for the same installation");
                    Require(((string)k.GetValue("ModifyPath")).Contains(job.Recovery) &&
                        (int)k.GetValue("EstimatedSize") == 2000000 / 1024 && (string)k.GetValue("LinkSHA256") == HashFile(Desktop.TestLink),
                        "maintain recovery command, size and shortcut");
                }
                Refuse(() => Desktop.Available(job,other), "unrelated installation conflict");
                Desktop.Unregister(job,other);
                Require(Names.Equals(Desktop.Registered(),job.Root), "another installation removed a registration");
                Desktop.Unregister(job,record);
                Require(Desktop.Registered() == null && !File.Exists(Desktop.TestLink), "shortcut or registration remained");
                File.WriteAllText(Desktop.TestLink,"existing user shortcut");
                bool warned = false;
                Desktop.Register(job,record,2000000,message => { warned = true; });
                Desktop.Unregister(job,record);
                Require(warned && File.ReadAllText(Desktop.TestLink) == "existing user shortcut","unrelated shortcut changed");
            }
            finally
            {
                Registry.CurrentUser.DeleteSubKey(Desktop.Key,false);
                if (File.Exists(Desktop.TestLink)) File.Delete(Desktop.TestLink);
            }
        }
        [STAThread]
        public static int Main(string[] args)
        {
            try
            {
                Application.EnableVisualStyles();
                Application.SetCompatibleTextRenderingDefault(false);
                string temp = Path.Combine(Path.GetDirectoryName(Here), "checks-" + Guid.NewGuid().ToString("N").Substring(0,10));
                string outDir = Path.Combine(Path.GetDirectoryName(Here),"views");
                Directory.CreateDirectory(outDir);
                Test(args[0],temp,outDir);
                return 0;
            }
            catch (Exception ex) { Console.Error.WriteLine(ex); return 1; }
        }
    }
}
