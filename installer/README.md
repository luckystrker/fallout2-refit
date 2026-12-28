# Fallout 2 Refit Setup

[Скачать для Windows](https://github.com/luckystrker/fallout2-refit/releases/download/1.0.1/Fallout2-Refit-Setup.exe) · [Инструкция для игроков](../README.md) · [English guide](../docs/README.en.md)

![Мастер Refit](../docs/media/setup-ru.png)

## Что меняется при установке

Мастер работает с правами текущего пользователя. Ему нужна доступная на запись локальная папка. Выберите установленную Fallout 2 с RP 2.3.3, sfall 4.5.2 и патчем высокого разрешения. Проверка `fallout2.exe` версии 1.02d использует SHA-256 `048684F802B05859E2B160FA358BE1B99075BF31B49A312A536645581AA16B5F`. Если файл не подходит, мастер остановится до копирования. Подмена EXE из незнакомой сборки может нарушить работу игры.

- Исходная папка используется только для чтения. Укажите новую или пустую папку вне игры. Мастер отклонит пересечение путей, сетевой диск и файловые ссылки.
- В `Game` попадают исполняемый файл игры, локальные данные, нужные библиотеки, настройки, папки `DATA`, `mods` и `Appearance`. Используйте доверенную установку, поскольку в копии остаются и установленные вами моды. Установщик не скачивает игру или моды.
- В копии Refit заменяет `ddraw.dll` своей сборкой sfall. Мастер включает управление спутниками и расширенные слоты, убирает дублирующую подсветку, отключает старый Inventory Filter и ранний Refit в списке загрузки. У постоянных прототипов RP сохраняется защита от записи.
- По умолчанию выбран оконный режим 1440 × 800. Переключатель языков вверху меняет язык самого мастера. Поле «Язык интерфейса» на втором шаге задаёт язык Refit в игре.
- При импорте копируется содержимое `DATA\SAVEGAME\SLOT…`, включая расширения sfall. Номера слотов и время изменения файлов сохраняются. Копии старых слотов видны в отдельной категории. Отказ от импорта оставляет пустую папку сохранений.
- Обычная установка добавляет запись для текущего пользователя в «Установленные приложения». Существующий чужой ярлык остаётся на месте. Переносной режим обходится без записи и ярлыка.

## Обновление Refit

1. Закройте игру и скачайте [установщик нового выпуска](https://github.com/luckystrker/fallout2-refit/releases/latest/download/Fallout2-Refit-Setup.exe). Он содержит нужную версию мода целиком. После скачивания подключение к интернету для обновления не требуется.
2. Если мастер открыл экран «Доступно обновление», проверьте путь и версии. Если на экране выбор исходной игры, нажмите **Обновить Refit** и укажите папку установленной копии или её подпапку `Game`. Нажмите **Проверить версию**.
3. Нажмите **Обновить до 1.0.1**. После завершения можно сразу продолжить игру или открыть резервную копию.

![Обновление установленного Refit с 0.1.0 до 1.0.1](../docs/media/update-ru.png)

При переходе с 0.1.0 мастер заменяет в `Game` только `ddraw.dll` и опись `Refit.install`. Прежние файлы остаются в `Recovery\<дата>-update\before`. Сохранения, история прохождений, параметры окна, клавиши и порядок загрузки модов остаются на месте. При ошибке замены мастер возвращает прежние файлы.

Мастер сравнивает установленную версию с версией внутри запущенного файла. Если они совпадают, доступно восстановление. Если установленная версия новее, мастер предложит открыть страницу выпусков на GitHub. Для обновления переносной копии нужна её исходная папка с описью. Копии разработчика, собранные через PowerShell, обновляются [скриптами сборки](../docs/build.md).

## Восстановление и удаление

Закройте игру. Откройте свежий установщик и укажите уже установленную папку Refit, где лежат `Game` и `Recovery`. Для переносной копии можно запустить сохранённый мастер `Recovery\Refit-Setup-….exe`. Служебная опись `Game\Refit.install` привязана к выбранному пути. При перемещении папки верните её на прежнее место для обслуживания.

**Восстановление** возвращает библиотеку и исправляет нужные параметры запуска. Изменяемые файлы сохраняются в `Recovery\<дата>-repair\before`. Язык, назначения клавиш, размер окна и сохранения остаются. Если потеряны данные самой игры, установите новую копию из исправной исходной папки.

**Удаление** требует подтверждения в мастере. Игра перемещается в `Recovery\<дата>-remove`, после чего удаляются только неизменённые файлы из описи. Остаются сохранения, настройки, дополнения, изменённые файлы и сам мастер. В этой же папке можно повторить установку. Для переноса прогресса в новую копию храните `DATA\SAVEGAME` и `RefitRecords.ini` вместе. Перед переносом сделайте резервную копию.

## Command line

Windows with .NET Framework 4.8. The GUI is bilingual. Choose a writable, non-nested local folder. Portable mode leaves the Windows app list and desktop alone. Keep the same installation path for repair and removal. The wizard cached inside `Recovery` detects its own copy.

| Option | Effect |
| --- | --- |
| `--check --game DIR --to DIR` | Validate the game, destination and space without installing |
| `--install --game DIR --to DIR` | Install a new copy. Default registration applies to the current user |
| `--language auto`, `--language ru`, `--language en` | Set the initial in-game interface language |
| `--size 1280x720` | Select 1280×720, 1440×800, 1600×900, 1920×1080 or 2560×1440 |
| `--import-saves` | Copy existing slot directories with timestamps |
| `--portable` or `--desktop` | Skip Windows integration or request a desktop shortcut |
| `--update --to DIR` | Upgrade an older installation using this installer. Accepts the Refit root or its Game subfolder. Equal versions are left alone. Downgrades are refused. |
| `--repair --to DIR` | Restore the current version and required configuration. Keep backups in Recovery |
| `--remove --to DIR` | Open the graphical removal confirmation |
| `--uninstall --to DIR` | Remove this installed copy without prompting. Retain saves, settings and changed files in Recovery |
| `--ru` or `--en` | Select the language used by setup |

For a silent check, run this from the download directory in PowerShell.

```powershell
$check = Start-Process -FilePath '.\Fallout2-Refit-Setup.exe' -WindowStyle Hidden -Wait -PassThru -ArgumentList '--check --game "D:\Games\Fallout 2" --to "D:\Games\Refit" --portable --en' -RedirectStandardOutput .\setup.out -RedirectStandardError .\setup.err
$check.ExitCode
```

Exit codes are `0` for success, `1` for a failed check or operation, `2` for invalid arguments and `3` for completion with a warning. A GUI run returns control after the window closes. Command-line operations write UTF-8 output when redirected.

See [building from source](../docs/build.en.md) and [setup tests](../tests/Test-Setup.ps1).
