# Controls and saved games

[Overview and setup](README.en.md) · [Русский](guide.md) · [Test notes in Russian](status.md)

Select `RU` or `EN` in the main menu, press `Ctrl+L` there or change the language in Interface settings. Auto detects the language of actual game strings. Refit translates its own interface. Dialogue, place names, items, quests and engine messages follow the installed game. Cyrillic needs compatible game fonts. When editing a search, `Tab` changes the input layout independently.

## Your first five minutes

1. Load a game or start a new one. The lower panel shows the log, HP, both hands and the current action. The Menu button opens character, map and party shortcuts. Click the current attack mode for more choices.
2. Press `K`. Drag Lockpick to slot 1 and First Aid to slot 7. Close the panel. Only those two icons appear on the right. `Q` collapses the rail and keeps its keys active. Select Auto, All 10 or Collapsed in Interface settings.
3. Press `I`, then `Ctrl+F` and type part of an item name. Click an item to select it or right-click for actions. Below 1122 pixels wide, use Space or Inspect for the card. Use the quick slot button or drag an item up to bind it.
4. Click a companion portrait and choose Two packs. An arrow shows the direction of the transfer. While looting, choose who carries the items with the To button. Each body or container has its own list.
5. In barter, put the items you want on each side. Automatic payment can draw on the party's cash. The protagonist determines prices. If you would overpay, Refit shows the difference and asks for confirmation.

**Sharing money.** Select money in a pack and click Amount... to preview both balances. Type a number, then press `Enter` to transfer or `Esc` to cancel. Give moves one coin. Hold `Shift` and click Give to send the whole stack.

**Quick slots.** Each party member has separate bindings. Left-click a Stimpak to treat the character you control. Right-click to choose a target or drag it onto a portrait. If a companion is out of reach, the log explains why and you keep the dose. Empty slots remember the item until you restock. To clear a slot in the field, hold `Ctrl` and right-click it. In the assignment window, just right-click.

**In the field.** Outside combat, right-click a door or a container to open its actions in the modern and custom profiles. If several objects overlap, choose one from the list. From the movement cursor in combat or in the classic profile, use `Alt` + right-click.

## Dialogue

Under Settings → Interface → Dialogue text, choose a size from 100% to 200%. Auto doubles the original font for speech, replies and conversation history. Other screens use separate settings.

Hover over the speaker’s text or your replies and use the mouse wheel to scroll each independently. `PgUp` and `PgDn` page through speech. Use the arrow keys to select a reply and `Enter` to confirm. Press `R` to toggle conversation history or `B` to trade when available.

## Modern defaults

| Keys | Action |
| --- | --- |
| `F1` | Help with current bindings and quick slot contents |
| `I`, `C`, `K` | Inventory, character, skills |
| `P`, `Z` | Pip-Boy journal, rest |
| `Tab` then Space · hold `M` | Local map, full screen and quick view |
| `WASD`, wheel, `Home` | Pan, zoom at the cursor from 100 to 200%, center on the character |
| `Shift`, `Alt` | Object outlines and item labels |
| Right-click ground or `Y` | Cycle the cursor mode |
| `1–0` · `Ctrl+1–8` | Quick slots and eight field skills |
| `Q`, `H`, `J` | Fold the quick slots, hide panels, expand the log |
| `F` or right-click in the quest log | Toggle a favorite |
| `G` · right-click a portrait | Party or individual orders |
| Double-click · `Shift` + click · `Ctrl` + click | Transfer one item, a whole stack or a chosen quantity |
| `F`, `B`, `X`, `R` | Start combat, switch hands, change attack, reload |
| Hold `V` · Space · `Enter` | Movement range, end turn, end combat |
| `F4`, `F5`, `F6`, `F7` | Save, load, quicksave, quickload |
| `O` or `Esc` in the field · `Ctrl+Enter` in settings | Open the game menu, apply settings |

## Where your progress lives

Setup places saves in `Game\DATA\SAVEGAME`. The build-from-source profile uses `.local\play\DATA\SAVEGAME`. Back up the saves together with `RefitRecords.ini` beside `fallout2.exe`. Refit uses this file to identify its own saves. Any save that cannot be verified is treated as an old save and protected from automatic overwrites.

Each playthrough keeps five quicksaves and ten autosaves by default. Only the oldest eligible save of the same type and playthrough rotates out. Manual saves stay separate. Continue selects the latest save of the active playthrough. A legacy save can only tell the journal about the progress the game recorded.

## Original game screens

Character creation, stealing, combat looting and some scripted actions still use the original windows. In supported views `F8` restores the stock interface for the current visit. Your personal settings are in `RefitPrefs.ini`. Companions still level up automatically. Growth previews are off by default.
