// SPDX-License-Identifier: GPL-3.0-or-later
using System;
using System.IO;
using System.Linq;
using System.Collections.Generic;
using System.Text.RegularExpressions;
using static Refit.Pack;

namespace Refit
{
    // Read and write one byte per character. Translating the game's localized
    // comments through either Windows-1251 or UTF-8 would destroy other locales.
    internal static class Settings
    {
        static string Read(string dir, string name, string fallback = "")
        {
            string file = Child(dir, name);
            CheckPath(file);
            if (!File.Exists(file)) return fallback;
            if (new FileInfo(file).Length > 8 * 1024 * 1024) throw new InvalidDataException(file);
            return Latin.GetString(File.ReadAllBytes(file));
        }
        static string Set(string text, string section, string key, string value, bool missingOnly = false)
        {
            string newline = text.Contains("\r\n") || !text.Contains("\n") ? "\r\n" : "\n";
            string header = @"(?im)^[ \t]*\[" + Regex.Escape(section) + @"\][^\r\n]*(?:\r?\n|\z)";
            string line = @"(?im)^([ \t]*" + Regex.Escape(key) + @"[ \t]*=[ \t]*)[^;\r\n]*";
            var block = Regex.Match(text, header + @"(?:(?!^[ \t]*\[)[\s\S])*");
            if (!block.Success)
                return text.TrimEnd('\r','\n') + newline + "[" + section + "]" + newline + key + "=" + value + newline;
            if (Regex.Matches(text, header).Count != 1)
                throw new InvalidDataException(T("Повтор раздела в настройках ", "Duplicate configuration section ") + section);
            string body = block.Value;
            if (Regex.IsMatch(body, line))
            {
                if (missingOnly) return text;
                body = Regex.Replace(body, line, m => m.Groups[1].Value + value);
            }
            else body = body.TrimEnd('\r','\n') + newline + key + "=" + value + newline;
            return text.Substring(0, block.Index) + body + text.Substring(block.Index + block.Length);
        }
        public static Dictionary<string,byte[]> Build(string root, Job o, bool fresh)
        {
            if (!Job.Sizes.Contains(o.Window) || o.Language < 0 || o.Language > 2) throw new ArgumentException("Language / window");
            var files = new Dictionary<string, byte[]>(Names);
            var ini = Latin.GetString(Resource("settings", Stamp.Settings));
            string main = Read(root, "fallout2.cfg");
            string draw = Read(root, "ddraw.ini");
            string res = Read(root, "f2_res.ini");
            if (String.IsNullOrWhiteSpace(main) || String.IsNullOrWhiteSpace(draw) || String.IsNullOrWhiteSpace(res))
                throw new InvalidDataException(T("Не хватает настроек игры. Нужна новая копия.", "Missing game settings. Install a new copy."));
            main = Set(main, "system", "master_patches", "data");
            main = Set(main, "system", "critter_patches", "data");
            main = Set(main, "system", "master_dat", "master.dat");
            main = Set(main, "system", "critter_dat", "critter.dat");
            files["fallout2.cfg"] = Latin.GetBytes(main);
            draw = Set(draw, "Input", "ToggleItemHighlightsKey", "0");
            draw = Set(draw, "Misc", "ExtraSaveSlots", "1");
            if (fresh) draw = Set(draw, "Misc", "SkipOpeningMovies", "1");
            files["ddraw.ini"] = Latin.GetBytes(draw);
            res = Set(res, "MAIN", "UAC_AWARE", "0");
            res = Set(res, "IFACE", "IFACE_BAR_MODE", "1");
            if (fresh)
            {
                string[] size = o.Window.Split('x');
                res = Set(res, "MAIN", "SCR_WIDTH", size[0]);
                res = Set(res, "MAIN", "SCR_HEIGHT", size[1]);
                res = Set(res, "MAIN", "WIN_DATA", "0");
                res = Set(res, "MAIN", "WINDOWED", "1");
                res = Set(res, "MAIN", "SCALE_2X", "0");
                res = Set(res, "IFACE", "IFACE_BAR_WIDTH", "640");
                res = Set(res, "IFACE", "IFACE_BAR_SIDE_ART", "0");
                files[Prefs] = Latin.GetBytes("[Options]\r\nInterfaceLanguage=" + o.Language + "\r\n");
            }
            files["f2_res.ini"] = Latin.GetBytes(res);
            const string mods = @"mods\sfall-mods.ini", order = @"mods\mods_order.txt";
            string sf = Read(root, mods);
            if (fresh) sf = Set(sf, "CombatControl", "Mode", "2");
            files[mods] = Latin.GetBytes(Set(sf, "Highlighting", "Key", "0"));
            string list;
            if (File.Exists(Child(root, order))) list = Read(root, order);
            else
            {
                var names = Directory.EnumerateFileSystemEntries(Path.Combine(root,"mods"), "*.dat")
                    .Select(p => Path.GetFileName(p)).OrderBy(n => n, Names);
                list = Latin.GetString(System.Text.Encoding.Default.GetBytes(String.Join("\r\n", names)));
            }
            list = Regex.Replace(list, @"(?im)^[ \t]*(?:InventoryFilter|Refit)\.dat[ \t]*(?:[;#][^\r\n]*)?\r?(?:\n|\z)", "");
            files[order] = Latin.GetBytes(list);
            if (!fresh)
            {
                ini = Set(Read(root, Config, ini), "Profile", "Native", "1");
                ini = Set(ini, "Profile", "FitWindow", "1", true);
                ini = Set(ini, "Diagnostics", "ScreenLog", "0", true);
                ini = Set(ini, "Extras", "GrowthPreview", "0", true);
            }
            files[Config] = Latin.GetBytes(ini);
            files[Library] = Resource("engine", Stamp.Library);
            files[@"Refit-LICENSE.txt"] = Resource("license");
            return files;
        }
    }
}
