// SPDX-License-Identifier: GPL-3.0-or-later
using System;
using System.IO;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Windows.Forms;
using static Refit.Pack;

namespace Refit
{
    internal static class Ink
    {
        internal static readonly Color Body = Color.FromArgb(25, 30, 28), Field = Color.FromArgb(14, 19, 17),
            Stripe = Color.FromArgb(52, 62, 56), Rim = Color.FromArgb(78, 90, 80), Muted = Color.FromArgb(173, 186, 173),
            White = Color.FromArgb(238, 238, 224), Amber = Color.FromArgb(250, 189, 85), Green = Color.FromArgb(140, 217, 150),
            Red = Color.FromArgb(255, 147, 113), Coal = Color.FromArgb(37, 26, 9);
        internal static Bitmap Load(string key)
        {
            using (var src = new MemoryStream(Resource(key)))
            using (var b = Image.FromStream(src))
                return new Bitmap(b);
        }
        public static void Fill(Graphics g, Color color, Rectangle box)
        {
            using (var b = new SolidBrush(color)) g.FillRectangle(b, box);
        }
        public static void RimBox(Graphics g, Color color, Rectangle box, int w)
        {
            using (var p = new Pen(color, w) { Alignment = PenAlignment.Inset })
                g.DrawRectangle(p, box.X, box.Y, box.Width - 1, box.Height - 1);
        }
    }

    internal enum Style { Primary, Neutral, Selected, Quiet, Warning, Choice }
    internal class KeyButton : Button
    {
        readonly Style kind;
        bool hot, down;
        public KeyButton(Style look)
        {
            kind = look;
            UseMnemonic = false;
            FlatStyle = FlatStyle.Flat;
            Cursor = Cursors.Hand;
            SetStyle(ControlStyles.AllPaintingInWmPaint | ControlStyles.UserPaint | ControlStyles.OptimizedDoubleBuffer, true);
        }
        protected override void OnMouseEnter(EventArgs e) { base.OnMouseEnter(e); hot = true; Invalidate(); }
        protected override void OnMouseLeave(EventArgs e) { base.OnMouseLeave(e); hot = down = false; Invalidate(); }
        protected override void OnMouseDown(MouseEventArgs e) { base.OnMouseDown(e); down = e.Button == MouseButtons.Left; Invalidate(); }
        protected override void OnMouseUp(MouseEventArgs e) { base.OnMouseUp(e); down = false; Invalidate(); }
        protected override void OnPaint(PaintEventArgs e)
        {
            var g = e.Graphics;
            bool primary = kind == Style.Primary;
            bool active = Enabled && hot;
            Color fg = !Enabled ? Ink.Rim : primary ? Ink.Coal : kind == Style.Warning ? Ink.Red :
                kind == Style.Selected ? Ink.Amber : kind == Style.Quiet ? (active ? Ink.White : Ink.Muted) : Ink.White;
            Color bg = !Enabled ? Ink.Body : primary ? (down ? Color.Goldenrod : active ? Color.FromArgb(255,210,128) : Ink.Amber) :
                down ? Ink.Field : active ? Ink.Stripe : kind == Style.Selected ? Color.FromArgb(57,48,30) :
                kind == Style.Choice ? Ink.Field : Ink.Body;
            g.Clear(bg);
            if (!primary && kind != Style.Quiet || !Enabled)
                Ink.RimBox(g, kind == Style.Selected ? Ink.Amber : active ? Ink.Muted : Ink.Rim, ClientRectangle, 1);
            Rectangle box = ClientRectangle;
            if (kind == Style.Choice)
            {
                int y = Height / 2, x = Width - Height / 2, r = Math.Max(4, Height / 9);
                using (var p = new Pen(Ink.Amber, Math.Max(2, Height / 24)))
                {
                    g.SmoothingMode = SmoothingMode.AntiAlias;
                    g.DrawLines(p, new [] { new Point(x-r,y-r/2), new Point(x,y+r/2), new Point(x+r,y-r/2) });
                }
                box.X += Height / 4;
                box.Width -= Height;
            }
            TextRenderer.DrawText(g, Text, Font, box, fg, TextFormatFlags.NoPrefix | TextFormatFlags.SingleLine |
                TextFormatFlags.VerticalCenter | TextFormatFlags.EndEllipsis | (kind == Style.Choice ? TextFormatFlags.Left : TextFormatFlags.HorizontalCenter));
            if (Focused && ShowFocusCues)
                ControlPaint.DrawFocusRectangle(g, Rectangle.Inflate(ClientRectangle, -4, -4), fg, bg);
        }
    }

    internal sealed class Switch : CheckBox
    {
        public Switch()
        {
            Cursor = Cursors.Hand;
            UseMnemonic = false;
            SetStyle(ControlStyles.UserPaint | ControlStyles.AllPaintingInWmPaint | ControlStyles.OptimizedDoubleBuffer, true);
        }
        protected override void OnPaint(PaintEventArgs e)
        {
            var g = e.Graphics;
            g.Clear(BackColor);
            int w = Height * 3 / 5;
            Rectangle box = new Rectangle(0, (Height - w)/2, w, w);
            Ink.Fill(g, Checked ? Ink.Amber : Ink.Field, box);
            Ink.RimBox(g, Checked ? Ink.Amber : Ink.Rim, box, Math.Max(1, Height / 20));
            if (Checked)
            using (var p = new Pen(Ink.Coal, Math.Max(2, w / 8f)))
            {
                g.SmoothingMode = SmoothingMode.AntiAlias;
                g.DrawLines(p, new [] { new Point(w/5, Height/2), new Point(w*2/5, Height/2+w/5), new Point(w*4/5, Height/2-w/4) });
            }
            box = new Rectangle(w*3/2, 0, Width-w*3/2, Height);
            TextRenderer.DrawText(g, Text, Font, box, Enabled ? Ink.White : Ink.Muted, TextFormatFlags.NoPrefix |
                TextFormatFlags.SingleLine | TextFormatFlags.VerticalCenter | TextFormatFlags.EndEllipsis);
            if (Focused && ShowFocusCues) ControlPaint.DrawFocusRectangle(g, box, Ink.White, BackColor);
        }
    }

    internal sealed class DropRenderer : ToolStripSystemRenderer
    {
        protected override void OnRenderToolStripBackground(ToolStripRenderEventArgs e)
        {
            Ink.Fill(e.Graphics, Ink.Field, e.AffectedBounds);
        }
        protected override void OnRenderToolStripBorder(ToolStripRenderEventArgs e)
        {
            Ink.RimBox(e.Graphics, Ink.Rim, e.ToolStrip.ClientRectangle, 1);
        }
        protected override void OnRenderMenuItemBackground(ToolStripItemRenderEventArgs e)
        {
            var item = e.Item as ToolStripMenuItem;
            if (item == null) return;
            Ink.Fill(e.Graphics,item.Selected ? Ink.Stripe : Ink.Field,new Rectangle(Point.Empty,item.Size));
            if (item.Checked)
                Ink.Fill(e.Graphics,Ink.Amber,new Rectangle(2,5,Math.Max(3,item.Height/10),item.Height-10));
        }
        protected override void OnRenderItemText(ToolStripItemTextRenderEventArgs e)
        {
            var item = e.Item as ToolStripMenuItem;
            Color color = item != null && item.Checked ? Ink.Amber : Ink.White;
            var bounds = new Rectangle(e.Item.Height/4,0,e.Item.Width-e.Item.Height/2,e.Item.Height);
            TextRenderer.DrawText(e.Graphics,e.Text,e.TextFont,bounds,color,TextFormatFlags.NoPrefix |
                TextFormatFlags.VerticalCenter | TextFormatFlags.SingleLine);
        }
    }

    internal sealed class Choice : KeyButton
    {
        readonly string[] choices;
        readonly Action<int> changed;
        int current;
        public Choice(string[] labels, int index, Action<int> action) : base(Style.Choice)
        {
            choices = labels;
            changed = action;
            current = index;
            Text = labels[index];
            AccessibleRole = AccessibleRole.ComboBox;
        }
        void Pick(int i)
        {
            current = i;
            Text = choices[i];
            changed(i);
            Invalidate();
        }
        protected override bool IsInputKey(Keys code)
        {
            return code == Keys.Up || code == Keys.Down || code == Keys.Left || code == Keys.Right || base.IsInputKey(code);
        }
        protected override void OnKeyDown(KeyEventArgs e)
        {
            if (e.KeyCode == Keys.Up || e.KeyCode == Keys.Left) Pick((current + choices.Length - 1) % choices.Length);
            else if (e.KeyCode == Keys.Down || e.KeyCode == Keys.Right) Pick((current + 1) % choices.Length);
            else { base.OnKeyDown(e); return; }
            e.Handled = true;
        }
        protected override void OnClick(EventArgs e)
        {
            var menu = new ContextMenuStrip { Font = Font, ShowImageMargin = false, ShowCheckMargin = false,
                MinimumSize = new Size(Width, 0), MaximumSize = new Size(Width, 0),
                BackColor = Ink.Field, ForeColor = Ink.White, Renderer = new DropRenderer() };
            for (int i = 0; i < choices.Length; i++)
            {
                int index = i;
                var option = new ToolStripMenuItem(choices[i]) { Checked = i == current, AutoSize = false, Width = Width - 2, Height = Height };
                option.Click += (s,a) => Pick(index);
                menu.Items.Add(option);
            }
            menu.Closed += (s,a) => BeginInvoke(new Action(menu.Dispose));
            menu.Show(this, 0, Height);
        }
    }

    internal sealed class Well : Panel
    {
        readonly TextBox input;
        public Well(string text, bool locked, Font font, Color colour)
        {
            DoubleBuffered = true;
            BackColor = Ink.Field;
            input = new TextBox { Text = text, ReadOnly = locked, BorderStyle = BorderStyle.None,
                BackColor = BackColor, ForeColor = colour, Font = font, ShortcutsEnabled = true, TabIndex = 0 };
            input.GotFocus += (s,e) => Invalidate();
            input.LostFocus += (s,e) => Invalidate();
            Controls.Add(input);
        }
        public TextBox Edit { get { return input; } }
        protected override void OnResize(EventArgs e)
        {
            base.OnResize(e);
            if (input != null) input.SetBounds(Height / 3, (Height - input.PreferredHeight)/2, Width - Height*2/3, input.PreferredHeight);
        }
        protected override void OnPaint(PaintEventArgs e)
        {
            Ink.RimBox(e.Graphics, ContainsFocus ? Ink.Amber : Ink.Rim, ClientRectangle, 1);
        }
    }
}
