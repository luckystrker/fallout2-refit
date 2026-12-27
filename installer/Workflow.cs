// SPDX-License-Identifier: GPL-3.0-or-later
using System;
using System.IO;
using System.Linq;
using System.Drawing;
using System.Threading;
using System.Threading.Tasks;
using System.Windows.Forms;
using System.Diagnostics;
using static Refit.Pack;

namespace Refit
{
    internal sealed partial class Wizard
    {
        void Manage()
        {
            bool update = new Version(record.Version) < new Version(Stamp.Version);
            Head(T("ОБСЛУЖИВАНИЕ", "MAINTENANCE"), update ? T("Доступно обновление", "Update available") :
                T("Refit уже установлен", "Refit is installed"),
                T("Версия в этой папке   ", "Installed version   ") + record.Version + "\n" +
                T("Версия установщика   ", "Setup version   ") + Stamp.Version);
            LabelLine(T("Копия игры", "Game copy"),226);
            PathBox(260, job.Game, "Fallout 2 Refit");
            Caption(T("Установщик проверит модуль Refit и исправит его настройки.\nСохранения и личные настройки останутся в игре.",
                "Setup will check the Refit module and repair its configuration.\nYour saves and personal preferences will stay in place."),
                X-2,328,Area,68,16,false,Ink.Muted);
            Key(T("Открыть папку","Open folder"),X,438,178,43,Style.Neutral,() => Open(job.Game));
            Key(T("Другая папка","Another folder"),X+195,438,178,43,Style.Quiet,() => {
                job.Root = ""; job.Portable = true; job.Desktop = false; Navigate(Page.Locations);
            });
            Key(T("Удалить Refit","Remove Refit"),X,565,160,45,Style.Warning,() => Navigate(Page.Confirm));
            Primary(update ? T("Обновить","Update") : T("Восстановить","Repair"),() => Work(Page.Manage,false));
        }
        void Confirm()
        {
            Head(T("УДАЛЕНИЕ","REMOVAL"), T("Удалить копию Refit?", "Remove this copy of Refit?"),
                T("Файлы исходной игры останутся на месте. Чтобы продолжить\nиграть в Refit после удаления, потребуется новая установка.",
                "The original game will stay in place. To play Refit again,\nyou will need to install a fresh copy."), Ink.Red);
            LabelLine(T("Удаляемая копия","Game to remove"),224);
            PathBox(258,job.Game,"Fallout 2 Refit");
            LabelLine(T("Папка восстановления", "Recovery folder"),330);
            PathBox(364,job.Recovery,"Recovery");
            Caption(T("Здесь останутся сохранения, настройки, изменённые\nфайлы и установщик.", "Your saves, settings, modified files and the installer\nwill stay here."),
                X-2,429,Area,72,16,false,Ink.Green);
            Back(() => Navigate(Page.Manage),T("Отмена","Cancel"));
            Key(T("Удалить копию", "Remove copy"),Edge-186,565,186,45,Style.Warning,() => Work(Page.Confirm,false));
            ActiveControl = cancel;
        }
        void ProgressPage()
        {
            string title = removed ? T("Сохраняем ваши файлы", "Keeping your files") :
                repaired ? T("Восстановление Refit","Repairing Refit") :
                installing ? T("Установка Refit","Installing Refit") : T("Проверка игры","Checking the game");
            Head(removed || repaired ? T("ОБСЛУЖИВАНИЕ","MAINTENANCE") : installing ?
                T("03 / 03    УСТАНОВКА","03 / 03    INSTALLATION") : T("01 / 03    УСТАНОВКА","01 / 03    INSTALLATION"),
                title,T("Дождитесь окончания операции, прежде чем запускать игру.", "Please keep Fallout 2 closed until the operation is complete."));
            number = Caption("0 %",X,231,Area,46,26,false,Ink.Amber,true);
            status = Caption("",X,330,Area,114,15,false,Ink.Muted,true, ContentAlignment.TopLeft);
            if (!committed) Back(CancelWork,T("Отмена","Cancel"));
        }
        void CancelWork()
        {
            if (!busy || committed || stop == null || stop.IsCancellationRequested) return;
            stop.Cancel();
            if (cancel != null) cancel.Enabled = false;
            status.Text = T("Отмена операции…", "Cancelling…");
        }
        void UpdateBar(int pct, string detail, bool mayStop)
        {
            if (!busy || stop.IsCancellationRequested) return;
            percent = pct;
            number.Text = pct.ToString() + " %";
            status.Text = detail;
            if (!mayStop) { committed = true; if (cancel != null) cancel.Enabled = false; }
            Invalidate(Box(X,294,Area,14));
        }
        void Inspect()
        {
            try
            {
                string to = Folder(job.Root);
                if (File.Exists(Path.Combine(to, "Game", Index)))
                {
                    record = Receipt.Load(job);
                    Navigate(Page.Manage);
                    return;
                }
                Work(Page.Locations,true);
            }
            catch (Exception e) { Error(e); }
        }
        void Error(Exception e)
        {
            MessageBox.Show(this, e.Message, "Fallout 2 Refit", MessageBoxButtons.OK, MessageBoxIcon.Warning);
        }
        async void Work(Page previous, bool inspect)
        {
            if (busy) return;
            removed = previous == Page.Confirm;
            repaired = previous == Page.Manage;
            installing = previous == Page.Options;
            stop = new CancellationTokenSource();
            busy = true;
            committed = removed || repaired;
            percent = 0;
            Navigate(Page.Busy);
            var token = stop.Token;
            try
            {
                if (inspect)
                {
                    status.Text = T("Проверка версий и подсчёт места на диске…", "Verifying versions and calculating disk space…");
                    plan = await Task.Run(() => new Plan(job, token), token);
                    token.ThrowIfCancellationRequested();
                    Navigate(Page.Options);
                }
                else
                {
                    var installer = new Setup(job, token, (pct,msg,can) =>
                        Invoke(new Action(() => UpdateBar(pct,msg,can))));
                    await Task.Run(() => {
                        if (removed) installer.Remove();
                        else if (repaired) installer.Repair();
                        else installer.Install(plan);
                    }, token);
                    result = installer.Backup;
                    warning = installer.Warnings;
                    Navigate(Page.Finished);
                }
            }
            catch (OperationCanceledException) { Navigate(previous); }
            catch (Exception ex)
            {
                Navigate(previous);
                Error(ex);
            }
            finally { busy = false; stop.Dispose(); stop = null; }
        }
        void Open(string dir)
        {
            try { Process.Start(new ProcessStartInfo(dir) { UseShellExecute = true }); }
            catch (Exception e) { Error(e); }
        }
        void Finish()
        {
            Head(T("ГОТОВО", "COMPLETE"), removed ? T("Refit удалён", "Refit removed") :
                repaired ? T("Refit восстановлен", "Refit repaired") : T("Можно играть", "Ready to play"),
                removed ? T("Сохранения и настройки скопированы в папку ниже.\nИсходную игру можно запускать как обычно.",
                            "Your saves and settings are in the folder below.\nLaunch the original game as usual.") :
                T("Для запуска используйте fallout2.exe из папки Game.\nВ главном меню можно сменить язык клавишами Ctrl + L.",
                  "Launch fallout2.exe in the Game folder to play.\nPress Ctrl + L in the main menu to switch interface language."), Ink.Green);
            string dir = removed ? result : job.Game;
            LabelLine(removed ? T("Сохранённые файлы", "Recovered files") : T("Игра с Refit", "Game with Refit"),227);
            PathBox(261,dir,"Fallout 2 Refit");
            Key(T("Открыть папку", "Open folder"),X,334,176,43,Style.Neutral,() => Open(dir));
            if (repaired && result != null)
                Key(T("Резервная копия","Backup"),X+190,334,183,43,Style.Neutral,() => Open(result));
            if (warning.Length > 0)
            {
                var warnings = Add(new TextBox { ReadOnly = true, BorderStyle = BorderStyle.None, Multiline = true,
                    ForeColor = Ink.Red, BackColor = Ink.Body, Font = Face(16,false), ScrollBars = ScrollBars.Vertical },X,409,Area,97);
                warnings.Text = warning;
            }
            else if (!removed)
            {
                Caption(T("I    Инвентарь       K    Быстрые слоты       Q    Свернуть", "I    Inventory       K    Quick slots       Q    Collapse"),
                    X,427,Area,47,15,false,Ink.Amber,true);
            }
            if (removed) Primary(T("Закрыть","Close"),Close);
            else
            {
                Back(Close,T("Закрыть","Close"));
                Primary(T("Играть","Play"), () => { try { Desktop.Launch(job); Close(); } catch (Exception e) { Error(e); } });
            }
        }
    }
}
