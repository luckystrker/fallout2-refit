// SPDX-License-Identifier: GPL-3.0-or-later
using System;
using System.IO;
using System.Linq;
using System.Threading;
using System.Threading.Tasks;
using System.Collections.Generic;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Diagnostics;
using System.Windows.Forms;
using static Refit.Pack;

namespace Refit
{
    internal enum Page { Locations, Existing, Options, Busy, Manage, Confirm, Finished }
    internal sealed partial class Wizard : Form
    {
        const int X = 398, Area = 556, Edge = X + Area, Width0 = 1000, Height0 = 632, Side = 352;
        readonly double scale;
        readonly Job job;
        readonly Bitmap wasteland = Ink.Load("wasteland"), mark = Ink.Load("wordmark");
        readonly Dictionary<string,Font> fonts = new Dictionary<string,Font>();
        Page page;
        Plan plan;
        Receipt record;
        CancellationTokenSource stop;
        bool busy, committed, installing, removed, repaired, updating;
        string result, warning = "";
        Label status, number;
        KeyButton cancel;
        int percent;
        public Wizard(Job options, bool confirm, double previewScale = 0)
        {
            job = options;
            AutoScaleMode = AutoScaleMode.None;
            DoubleBuffered = true;
            StartPosition = FormStartPosition.CenterScreen;
            FormBorderStyle = FormBorderStyle.FixedSingle;
            MaximizeBox = false;
            BackColor = Ink.Body;
            ForeColor = Ink.White;
            Text = "Fallout 2 Refit";
            Icon = Icon.ExtractAssociatedIcon(Here);
            var screen = Screen.FromPoint(Cursor.Position).WorkingArea;
            using (var g = CreateGraphics()) scale = previewScale > 0 ? previewScale : Math.Min(g.DpiX/96d,
                Math.Min((screen.Width - 18d) / Width0, (screen.Height - 55d * g.DpiX / 96d) / Height0));
            ClientSize = new Size(P(Width0), P(Height0));
            FormClosing += (s,e) => {
                if (busy) { e.Cancel = true; CancelWork(); }
            };
            if (confirm || File.Exists(Path.Combine(job.Game, Index)))
            {
                record = Receipt.Load(job);
                Navigate(confirm ? Page.Confirm : Page.Manage);
            }
            else Navigate(Page.Locations);
        }
        protected override void Dispose(bool disposing)
        {
            base.Dispose(disposing);
            if (!disposing) return;
            wasteland.Dispose();
            mark.Dispose();
            foreach (var f in fonts.Values) f.Dispose();
        }
        int P(int n) { return (int)Math.Round(scale * n); }
        Rectangle Box(int x, int y, int w, int h) { return new Rectangle(P(x), P(y), P(w), P(h)); }
        Font Face(int n, bool bold, bool code = false)
        {
            string key = n + "/" + bold + "/" + code;
            if (!fonts.ContainsKey(key))
                fonts.Add(key, new Font(code ? "Consolas" : bold ? "Segoe UI Semibold" : "Segoe UI",
                    (float)(scale * n), FontStyle.Regular, GraphicsUnit.Pixel));
            return fonts[key];
        }
        protected override void OnPaint(PaintEventArgs e)
        {
            base.OnPaint(e);
            var g = e.Graphics;
            if (scale <= 0) return;
            g.InterpolationMode = InterpolationMode.HighQualityBicubic;
            g.PixelOffsetMode = PixelOffsetMode.HighQuality;
            g.DrawImage(wasteland, Box(0, 0, Side, Height0));
            g.DrawImage(mark, Box(52, 43, 248, 111));
            using (var shade = new LinearGradientBrush(Box(0, 493, Side, 141), Color.Transparent, Color.FromArgb(229,9,13,12), 90f))
                g.FillRectangle(shade, Box(0,493,Side,139));
            Ink.Fill(g, Ink.Stripe, Box(Side,0,1,Height0));
            Ink.Fill(g, Ink.Stripe, Box(X,539,Area,1));
            Ink.Fill(g, Color.FromArgb(190,209,138,61), Box(36,589,22,2));
            TextRenderer.DrawText(g, "REFIT   /   v" + Stamp.Version, Face(14,false,true), Box(66,576,236,27),
                Color.FromArgb(237,202,145), TextFormatFlags.NoPadding | TextFormatFlags.SingleLine | TextFormatFlags.VerticalCenter);
            if (page == Page.Busy)
            {
                Ink.Fill(g, Ink.Field, Box(X,294,Area,14));
                int filled = Area * percent / 100;
                if (filled != 0) Ink.Fill(g, Ink.Amber, Box(X,294,filled,14));
                for (int i = 1; i < 40; i++) Ink.Fill(g, Ink.Body, Box(X + i*Area/40,294,1,14));
            }
        }
        TControl Add<TControl>(TControl control, int x, int y, int w, int h) where TControl:Control
        {
            control.Bounds = Box(x, y, w, h);
            control.TabIndex = Controls.Count;
            Controls.Add(control);
            return control;
        }
        Label Caption(string msg, int x, int y, int w, int h, int size = 17, bool bold = false,
            Color? ink = null, bool code = false, ContentAlignment align = ContentAlignment.MiddleLeft)
        {
            return Add(new Label { Text = msg, Font = Face(size,bold,code), ForeColor = ink ?? Ink.White, UseMnemonic = false,
                AutoSize = false, TextAlign = align, BackColor = Ink.Body }, x,y,w,h);
        }
        KeyButton Key(string text, int x, int y, int w, int h, Style kind, Action click, int size = 16)
        {
            var b = new KeyButton(kind) { Text = text, Font = Face(size,true), BackColor = Ink.Body };
            b.Click += (s,a) => click();
            return Add(b, x,y,w,h);
        }
        void Primary(string text, Action click, int width = 187)
        {
            var b = Key(text, Edge-width,565,width,45, Style.Primary, click, 17);
            AcceptButton = b;
        }
        void Back(Action click, string text = null)
        {
            cancel = Key(text ?? T("Назад", "Back"), X,565,126,45, Style.Neutral, click);
        }
        void LabelLine(string text, int y) { Caption(text, X-2,y,Area,25,16,true); }
        TextBox PathBox(int y, string path, string label, bool edit = false)
        {
            var box = Add(new Well(path, !edit, Face(16,false), Ink.White), X,y,edit ? Area-128 : Area,45);
            box.Edit.AccessibleName = label;
            return box.Edit;
        }
        Switch Toggle(int y, string title, bool value, Action<bool> change)
        {
            var c = Add(new Switch { Text = title, Checked = value, Font = Face(17,false), BackColor = Ink.Body }, X,y,Area,33);
            c.CheckedChanged += (s,e) => change(c.Checked);
            return c;
        }
        void Select(int x, int y, string title, string[] labels, int index, Action<int> change)
        {
            Caption(title, x-2,y-32,259,27,16,true);
            Add(new Choice(labels,index,change) { AccessibleName = title, Font = Face(16,false) }, x,y,264,45);
        }
        void Languages()
        {
            Key("RU", Edge-96,34,48,32, Russian ? Style.Selected : Style.Quiet, () => { Russian = true; Navigate(page); },14);
            Key("EN", Edge-48,34,48,32, !Russian ? Style.Selected : Style.Quiet, () => { Russian = false; Navigate(page); },14);
        }
        void Head(string tag, string title, string note, Color? colour = null)
        {
            Caption(tag, X-1,34,Area-102,32,16,false,colour ?? Ink.Amber,true);
            Caption(title, X-4,91,Area+8,53,35,true);
            Caption(note, X-2,155,Area+3,63,17,false,Ink.Muted,false, ContentAlignment.TopLeft);
        }
        void Navigate(Page next)
        {
            SuspendLayout();
            page = next;
            AcceptButton = null;
            cancel = null;
            while (Controls.Count != 0) Controls[0].Dispose();
            if (page != Page.Busy) Languages();
            switch (page)
            {
                case Page.Locations: Locations(); break;
                case Page.Existing: Existing(); break;
                case Page.Options: Options(); break;
                case Page.Manage: Manage(); break;
                case Page.Confirm: Confirm(); break;
                case Page.Busy: ProgressPage(); break;
                case Page.Finished: Finish(); break;
            }
            ResumeLayout(true);
            var b = AcceptButton as Control;
            if (b != null) ActiveControl = b;
            Invalidate(true);
        }
        protected override bool ProcessCmdKey(ref Message msg, Keys key)
        {
            if (key == Keys.Escape)
            {
                if (cancel != null) cancel.PerformClick();
                else if (!busy) Close();
                return true;
            }
            return base.ProcessCmdKey(ref msg, key);
        }
        void Locations()
        {
            Head(T("01 / 03    УСТАНОВКА", "01 / 03    INSTALLATION"),
                T("Где установлена игра?", "Where is Fallout 2 installed?"),
                T("Нужна Fallout 2 версии 1.02d с Restoration Project 2.3.3,\nsfall 4.5.2 и патчем высокого разрешения.",
                  "Choose Fallout 2 v1.02d with Restoration Project 2.3.3,\nsfall 4.5.2 and the High Resolution Patch."));
            string a = T("Исходная игра", "Original game"), b = T("Папка для Refit", "Refit folder");
            LabelLine(a,225);
            var source = PathBox(259, job.Source, a, true);
            source.TextChanged += (s,e) => job.Source = source.Text;
            Key(T("Выбрать", "Browse"), Edge-116,259,116,45,Style.Neutral, () => {
                using (var chooser = new OpenFileDialog { Title = T("Выберите fallout2.exe", "Choose fallout2.exe"),
                    Filter = "Fallout 2|fallout2.exe", CheckFileExists = true, RestoreDirectory = true })
                {
                    if (Directory.Exists(source.Text)) chooser.InitialDirectory = source.Text;
                    if (chooser.ShowDialog(this) == DialogResult.OK) source.Text = Path.GetDirectoryName(chooser.FileName);
                }
            });
            LabelLine(b,331);
            var dest = PathBox(365, job.Root, b, true);
            dest.TextChanged += (s,e) => job.Root = dest.Text;
            Key(T("Выбрать", "Browse"), Edge-116,365,116,45,Style.Neutral, () => {
                using (var chooser = new FolderBrowserDialog { Description = T("Выберите пустую папку для Refit", "Choose an empty folder for Refit"),
                    ShowNewFolderButton = true })
                {
                    if (Directory.Exists(dest.Text)) chooser.SelectedPath = dest.Text;
                    if (chooser.ShowDialog(this) == DialogResult.OK) dest.Text = chooser.SelectedPath;
                }
            });
            Caption(T("Refit создаст отдельную копию. Исходная игра и все\nсохранения останутся на месте.",
                "Refit will create a separate copy. Your original game and\nall its saves will remain untouched."), X-2,436,Area,63,16,false,Ink.Green);
            Key(T("Лицензия", "License"), X-10,565,104,45,Style.Quiet, License);
            Key(T("Обновить Refit", "Update Refit"), X+143,565,192,45,Style.Neutral, () => Navigate(Page.Existing));
            Primary(T("Проверить", "Check files"), Inspect);
        }
        void Options()
        {
            Head(T("02 / 03    УСТАНОВКА", "02 / 03    INSTALLATION"),
                T("Настройка Refit", "Set up Refit"),
                T("Проверка пройдена. Реплики и названия предметов\nостанутся на языке вашей игры.",
                  "The game files passed verification. Dialogue and item names\nwill keep the language of your original game."), Ink.Green);
            Select(X,246,T("Язык интерфейса", "Interface language"), new [] { T("Как в игре","Match game"), "Русский", "English" },
                job.Language, i => job.Language = i);
            Select(X+292,246,T("Размер окна", "Window size"), Job.Sizes.Select(sz => sz.Replace("x","  ×  ")).ToArray(),
                Array.IndexOf(Job.Sizes,job.Window), i => job.Window = Job.Sizes[i]);
            if (plan.Slots == 0) job.Saves = false;
            var saves = Toggle(323,T("Скопировать сохранения", "Copy existing saves") + "   (" + plan.Slots + ")",job.Saves,v => job.Saves = v);
            saves.Enabled = plan.Slots > 0;
            var shortcut = Toggle(368,T("Создать ярлык на рабочем столе", "Create a desktop shortcut"),job.Desktop,v => job.Desktop = v);
            shortcut.Enabled = !job.Portable;
            Toggle(413,T("Переносная копия без регистрации в Windows", "Portable copy without Windows registration"),job.Portable,
                v => { job.Portable = v; if (v) shortcut.Checked = false; shortcut.Enabled = !v; });
            var size = Caption("", X-2,476,Area,33,16,false,Ink.Muted);
            Action refresh = () => size.Text = T("Нужно на диске   ", "Disk space needed   ") + Size(plan.Required);
            refresh();
            saves.CheckedChanged += (s,a) => refresh();
            Back(() => Navigate(Page.Locations));
            Primary(T("Установить", "Install"), () => Work(Page.Options, false));
        }
        void License()
        {
            using (var f = new Form { ClientSize = new Size(P(790),P(530)), StartPosition = FormStartPosition.CenterParent,
                Text = "Fallout 2 Refit  /  GPL-3.0-or-later", BackColor = Ink.Field, ShowInTaskbar = false, Icon = Icon })
            {
                var text = new TextBox { Font = Face(14,false,true), ReadOnly = true, Dock = DockStyle.Fill, Multiline = true,
                    BackColor = Ink.Field, ForeColor = Ink.White, BorderStyle = BorderStyle.None, ScrollBars = ScrollBars.Vertical };
                text.Text = Utf.GetString(Resource("license")).Replace("\r\n","\n").Replace("\n","\r\n");
                f.Padding = new Padding(P(18)); f.Controls.Add(text); f.ShowDialog(this);
            }
        }
    }
}
