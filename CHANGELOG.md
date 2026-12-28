# Fallout 2 Refit

## [1.0.1](https://github.com/luckystrker/fallout2-refit/releases/tag/1.0.1) · 2026-12-28

[Установщик для Windows](https://github.com/luckystrker/fallout2-refit/releases/download/1.0.1/Fallout2-Refit-Setup.exe) · [Как обновиться](installer/README.md) · [Все изменения в коде](https://github.com/luckystrker/fallout2-refit/compare/v0.1.0...1.0.1)

### Обновление установленного Refit

- В мастере появилась отдельная кнопка **Обновить Refit**. Укажите папку установки или её подпапку `Game`. Перед подтверждением мастер покажет установленную и предлагаемую версии.
- При переходе с 0.1.0 сохраняются прохождения, настройки, клавиши и порядок загрузки модов. Предыдущие файлы попадают в `Recovery`. При ошибке замены мастер возвращает их на место.
- Команда `--update --to DIR` обновляет существующую копию. Повторный запуск с той же версией ничего не меняет. Понижение версии заблокировано.

### Диалоги

- «Авто» увеличивает оригинальный шрифт реплик, ответов и истории до 200%. Доступны дополнительные размеры 175% и 200%. Выбранный вручную размер сохранится.
- На широких экранах в окне разговора больше места для текста. Исправлены переносы и отступы для длинных ответов и двузначных номеров.
- После выхода из диалога, в том числе через торговлю, штатное меню больше не дублирует нижнюю панель Refit. Скрытая клавишей `H` панель остаётся скрытой.

### English

- Choose **Update Refit** in the [Windows installer](https://github.com/luckystrker/fallout2-refit/releases/download/1.0.1/Fallout2-Refit-Setup.exe) and select your existing Refit folder or its `Game` subfolder. Setup shows both versions and backs up the replaced files in `Recovery`. Saves, preferences, bindings and mod order stay in place.
- Use `--update --to DIR` for an unattended upgrade. Repeating the same version leaves the installation unchanged. Downgrades are blocked.
- Auto now doubles the original dialogue font. Manual choices include 175% and 200%. Wider text panels, improved wrapping and room for two-digit reply numbers make long conversations easier to read.
- Fixed the original bottom bar reappearing after dialogue or barter. The `H` setting survives the transition.

## [0.1.0](https://github.com/luckystrker/fallout2-refit/releases/tag/v0.1.0) · 2026-12-27

Первый выпуск для Windows. [Установка и скриншоты](README.md) · [Управление](docs/guide.md) · [Что проверено](docs/status.md)

- В инвентаре есть поиск, категории, вес каждой стопки, сравнение и выбор руки. Два рюкзака открываются рядом. У контейнера можно сразу выбрать, кому достанется добыча.
- В торговле видны обе стороны сделки. Разницу можно доплатить деньгами отряда. Переплата требует подтверждения.
- Pip-Boy хранит избранные задания и историю этапов. На карте видны разведанные участки и выходы. Перед поездкой можно оценить время и расход топлива.
- Правый ряд быстрых клавиш принимает предметы и навыки. Его можно свернуть. Нижняя панель показывает обе руки и стоимость действия.
- Ходом спутника управляет игрок. Доступны лента ходов, дальность перемещения и шансы прицеливания. Исправлена потеря управления при начале боя из панели оружия.
- Прохождения разделены. Быстрые и автоматические сохранения учитывают свои лимиты, старые записи доступны отдельно. Есть настройки управления, камеры, масштаба и языка.
- Двуязычный установщик создаёт отдельную копию игры. Он умеет импортировать сохранения, восстанавливать Refit и оставлять изменённые файлы при удалении. Сохранена защита прототипов RP от записи.

### English

First Windows release. [Installation and screenshots](docs/README.en.md) · [Controls](docs/guide.en.md)

- Search, sort and compare gear, move stacks between two packs and choose who receives loot.
- Review both sides of a trade, settle the difference with party funds and check overpayment before confirming.
- Pin quests, track their history, inspect explored areas and estimate travel time and fuel.
- Keep both hands visible. Assign items and skills to the collapsible quick bar.
- Direct companions on their turns, review initiative, inspect movement range and aim at body parts. Fixed input after starting a fight from a hand slot.
- Organize saves by playthrough with separate quick and automatic limits. Change language, bindings, camera and zoom.
- Install a separate game copy with the RU/EN wizard. Optionally import saves. Repair and removal preserve user changes in Recovery. Permanent RP prototypes keep read-only protection.
