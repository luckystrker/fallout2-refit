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
        void Existing()
        {
            Head(T("ОБНОВЛЕНИЕ", "UPDATE"), T("Где установлен Refit?", "Where is Refit installed?"),
                T("Выберите папку с Game и Recovery или саму папку Game.\nИсходная Fallout 2 для обновления не нужна.",
                  "Choose the folder with Game and Recovery, or Game itself.\nYou can update without the original Fallout 2 folder."));
            string label = T("Установленная копия Refit", "Installed Refit folder");
            LabelLine(label,226);
            var dest = PathBox(260, job.Root, label, true);
            dest.TextChanged += (s,e) => job.Root = dest.Text;
            Key(T("Выбрать", "Browse"), Edge-116,260,116,45,Style.Neutral, () => {
                using (var chooser = new FolderBrowserDialog { Description = label, ShowNewFolderButton = false })
                {
                    if (Directory.Exists(dest.Text)) chooser.SelectedPath = dest.Text;
                    if (chooser.ShowDialog(this) == DialogResult.OK) dest.Text = chooser.SelectedPath;
                }
            });
            Caption(T("Сначала мастер покажет обе версии. Вы сможете\nпроверить папку и подтвердить обновление.",
                      "Setup will show both versions first. You can review\nthe folder before confirming the update."),
                    X-2,338,Area,70,16,false,Ink.Green);
            Back(() => Navigate(Page.Locations));
            Primary(T("Проверить версию", "Check version"), () => {
                try { record = Receipt.ForUpdate(job); Navigate(Page.Manage); }
                catch (Exception e) { Error(e); }
            },213);
        }

        void Manage()
        {
            bool update = record.CompareToSetup < 0;
            bool newer = record.CompareToSetup > 0;
            Head(T("ОБСЛУЖИВАНИЕ", "MAINTENANCE"), update ? T("Доступно обновление", "Update available") :
                newer ? T("У вас более новая версия", "Newer version installed") :
                T("Эта версия уже установлена", "This version is installed"),
                T("Версия в этой папке   ", "Installed version   ") + record.Version + "\n" +
                T("Версия установщика   ", "Setup version   ") + Stamp.Version);
            LabelLine(T("Копия игры", "Game copy"),226);
            PathBox(260, job.Game, "Fallout 2 Refit");
            string note = update ?
                T("Сохранения, настройки и другие моды останутся на месте.\nМастер сохранит прежнюю версию в Recovery.",
                  "Your saves, preferences and other mods will stay in place.\nSetup will back up the previous version in Recovery.") :
                newer ? T("Этот мастер старше установленной версии.\nСкачайте свежий установщик со страницы выпусков.",
                          "This installer is older than your copy. Download the latest\ninstaller from the releases page.") :
                T("Для обновления скачайте новый установщик с GitHub.\nВосстановление исправит файлы текущей версии.",
                  "To update, get a newer installer from GitHub. Repair fixes\nthe files of your current version.");
            Caption(note,X-2,328,Area,72,16,false,update ? Ink.Green : Ink.Muted);
            Key(T("Открыть папку","Open folder"),X,438,178,43,Style.Neutral,() => Open(job.Game));
            Key(T("Другая папка","Another folder"),X+195,438,178,43,Style.Quiet,() => {
                job.Root = ""; job.Portable = true; job.Desktop = false; Navigate(Page.Locations);
            });
            Key(T("Удалить Refit","Remove Refit"),X,565,160,45,Style.Warning,() => Navigate(Page.Confirm));
            if (newer)
                Primary(T("Версия на GitHub", "Latest on GitHub"), () => Open(Desktop.Releases),214);
            else
            {
                if (!update) Key(T("Версии на GitHub", "Releases on GitHub"),X+388,438,168,43,Style.Quiet,() => Open(Desktop.Releases),15);
                Primary(update ? T("Обновить до ","Update to ") + Stamp.Version : T("Восстановить","Repair"),
                    () => Work(Page.Manage,false),update ? 226 : 187);
            }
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
                updating ? T("Обновление Refit","Updating Refit") :
                repaired ? T("Восстановление Refit","Repairing Refit") :
                installing ? T("Установка Refit","Installing Refit") : T("Проверка игры","Checking the game");
            Head(removed || repaired || updating ? T("ОБСЛУЖИВАНИЕ","MAINTENANCE") : installing ?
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
            updating = previous == Page.Manage && record.CompareToSetup < 0;
            repaired = previous == Page.Manage && !updating;
            installing = previous == Page.Options;
            stop = new CancellationTokenSource();
            busy = true;
            committed = removed || repaired || updating;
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
                        else if (updating) installer.Update();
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
                updating ? T("Refit обновлён до ", "Refit updated to ") + Stamp.Version :
                repaired ? T("Refit восстановлен", "Refit repaired") : T("Можно играть", "Ready to play"),
                removed ? T("Сохранения и настройки скопированы в папку ниже.\nИсходную игру можно запускать как обычно.",
                            "Your saves and settings are in the folder below.\nLaunch the original game as usual.") :
                updating ? T("Сохранения и настройки остались на месте.\nМожно продолжить прохождение.",
                             "Your saves and settings are in place.\nYou can resume your game.") :
                T("Для запуска используйте fallout2.exe из папки Game.\nВ главном меню можно сменить язык клавишами Ctrl + L.",
                  "Launch fallout2.exe in the Game folder to play.\nPress Ctrl + L in the main menu to switch interface language."), Ink.Green);
            string dir = removed ? result : job.Game;
            LabelLine(removed ? T("Сохранённые файлы", "Recovered files") : T("Игра с Refit", "Game with Refit"),227);
            PathBox(261,dir,"Fallout 2 Refit");
            Key(T("Открыть папку", "Open folder"),X,334,176,43,Style.Neutral,() => Open(dir));
            if ((repaired || updating) && result != null)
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
