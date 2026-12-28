// SPDX-License-Identifier: GPL-3.0-or-later
using System;
using System.IO;
using System.Linq;
using System.Collections.Generic;
using System.Threading;
using System.Windows.Forms;
using static Refit.Pack;

namespace Refit
{
    internal static class Program
    {
        const string Usage = "Fallout2-Refit-Setup.exe [--ru|--en] [--to DIR] [--game DIR]\n" +
            "  --check|--install --game DIR --to DIR [--portable | --desktop] [--import-saves]\n" +
            "                   [--language auto|ru|en] [--size 1440x800]\n" +
            "  --update --to DIR   (existing Refit folder or its Game subfolder)\n" +
            "  --repair|--uninstall --to DIR\n" +
            "  --remove --to DIR   (confirm in the wizard)";
        [STAThread]
        public static int Main(string[] args)
        {
            bool interactive = !args.Any(s => new [] { "--check", "--install", "--update", "--repair", "--uninstall", "--help" }.Contains(s));
            try
            {
                if (!interactive)
                {
                    Console.SetOut(new StreamWriter(Console.OpenStandardOutput(), Utf) { AutoFlush = true });
                    Console.SetError(new StreamWriter(Console.OpenStandardError(), Utf) { AutoFlush = true });
                }
                bool first;
                using (var one = new Mutex(true, @"Local\Fallout2.Refit.Setup", out first))
                {
                    if (!first) throw new IOException(T("Другое окно установки уже открыто.", "Setup is already open."));
                    if (args.Contains("--help")) { Console.WriteLine(Usage); return 0; }
                    var job = new Job();
                    string action = "";
                    var used = new HashSet<string>();
                    for (int i = 0; i < args.Length; i++)
                    {
                        string key = args[i];
                        if (!used.Add(key)) throw new ArgumentException(Usage);
                        Func<string> value = () => {
                            if (++i >= args.Length || args[i].StartsWith("--")) throw new ArgumentException(Usage);
                            return args[i];
                        };
                        switch (key)
                        {
                            case "--check": case "--install": case "--update": case "--repair": case "--uninstall": case "--remove":
                                if (action != "") throw new ArgumentException(Usage);
                                action = key;
                                break;
                            case "--ru": case "--en": Russian = key == "--ru"; break;
                            case "--game": job.Source = value(); break;
                            case "--to": job.Root = value(); break;
                            case "--desktop": job.Desktop = true; break;
                            case "--portable": job.Portable = true; break;
                            case "--import-saves": job.Saves = true; break;
                            case "--size": job.Window = value(); break;
                            case "--language": job.Language = Array.IndexOf(new [] { "auto","ru","en" }, value()); break;
                            default: throw new ArgumentException(Usage);
                        }
                    }
                    if (action == "--update" && used.Any(k => k != "--update" && k != "--to" && k != "--ru" && k != "--en"))
                        throw new ArgumentException(Usage);
                    if (job.Language < 0 || !Job.Sizes.Contains(job.Window) || (job.Portable && job.Desktop) ||
                        (used.Contains("--ru") && used.Contains("--en")) || (action != "" && job.Root == null))
                        throw new ArgumentException(Usage);
                    if (interactive)
                    {
                        Application.EnableVisualStyles();
                        Application.SetCompatibleTextRenderingDefault(false);
                        if (job.Root == null) job.Root = Desktop.DefaultPath();
                        if (job.Source == null) job.Source = Desktop.FindGame();
                        if (!used.Contains("--portable")) job.Desktop = true;
                        using (var form = new Wizard(job, action == "--remove")) Application.Run(form);
                        return 0;
                    }
                    var setup = new Setup(job, CancellationToken.None, (n, text, canStop) => {});
                    if (action == "--check" || action == "--install")
                    {
                        if (job.Source == null) throw new ArgumentException(Usage);
                        var plan = new Plan(job, CancellationToken.None);
                        Desktop.Available(job, new Receipt { Portable = job.Portable });
                        Console.WriteLine("Fallout 2 1.02d / RP 2.3.3 / sfall 4.5.2 / " + plan.Slots + " saves / " + plan.Required + " bytes");
                        if (action == "--install") setup.Install(plan);
                    }
                    else if (action == "--update")
                    {
                        bool updated = setup.Update();
                        Console.WriteLine(updated ? T("Refit обновлён до ", "Refit updated to ") + Stamp.Version :
                            T("Эта версия уже установлена. Refit ", "This version is already installed. Refit ") + Stamp.Version);
                    }
                    else if (action == "--repair") setup.Repair();
                    else if (action == "--uninstall") setup.Remove();
                    else throw new ArgumentException(Usage);
                    if (setup.Backup != null) Console.WriteLine(setup.Backup);
                    if (setup.Warnings.Length > 0) { Console.Error.WriteLine(setup.Warnings); return 3; }
                    return 0;
                }
            }
            catch (Exception ex)
            {
                if (interactive) MessageBox.Show(ex.Message, "Fallout 2 Refit", MessageBoxButtons.OK, MessageBoxIcon.Warning);
                else Console.Error.WriteLine(ex.Message);
                return ex is ArgumentException ? 2 : 1;
            }
        }
    }
}
