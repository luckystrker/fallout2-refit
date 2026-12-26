# Fallout 2 Refit

[Русский](../README.md) · [Test notes in Russian](status.md) · [Design in Russian](design.md)

Refit is a Windows interface mod for Fallout 2 with Restoration Project 2.3.3 and sfall 4.5.2. Search a container, compare its contents with Sulik's equipment and give him the items directly. In combat you can play each companion's turn. Character creation, traits, perks and automatic companion progression keep the game's rules.

**Test build for a separate copy of the game.** Refit is compiled into sfall. It uses the palette, bitmap fonts, artwork, item descriptions and quests from your own installation. The public repository contains source files, tools and tests.

## Playing

Once the copy is ready, double-click [Play-Refit.cmd](../Play-Refit.cmd). It starts `.local\play\fallout2.exe` in its own working directory. Playing a prepared copy does not require PowerShell or Visual Studio.

**Language.** Select `RU` or `EN` in the main menu, press `Ctrl+L` there or change the language in Interface settings. Auto detects the language of actual game strings. Refit translates its own interface. Dialogue, place names, items, quests and engine messages follow the installed game. Cyrillic needs compatible game fonts. When editing a search, `Tab` changes the input layout independently.

### Your first five minutes

1. Load a game or start a new one. The lower panel shows the log, HP, both hands and the current action. The Menu button opens character, map and party shortcuts. Click the current attack mode for more choices.
2. Press `K`. Drag Lockpick to slot 1 and First Aid to slot 7. Close the panel. Only those two icons appear on the right. `Q` collapses the rail and keeps its keys active. Select Auto, All 10 or Collapsed in Interface settings.
3. Press `I`, then `Ctrl+F` and type part of an item name. Click an item to select it or right-click for actions. Below 1122 pixels wide, use Space or Inspect for the card. Use the quick slot button or drag an item up to bind it.
4. Click a companion portrait and choose Two packs. An arrow shows the direction of the transfer. While looting, choose who carries the items with the To button. Each body or container has its own list.
5. In barter, put the items you want on each side. Automatic payment can draw on the party's cash. The protagonist determines prices. If you would overpay, Refit shows the difference and asks for confirmation.

**Sharing money.** Select money in a pack and click Amount... to preview both balances. Type a number, then press `Enter` to transfer or `Esc` to cancel. Give moves one coin. Hold `Shift` and click Give to send the whole stack.

**Quick slots.** Each party member has separate bindings. Left-click a Stimpak to treat the character you control. Right-click to choose a target or drag it onto a portrait. If a companion is out of reach, the log explains why and you keep the dose. Empty slots remember the item until you restock. To clear a slot in the field, hold `Ctrl` and right-click it. In the assignment window, just right-click.

**In the field.** Outside combat, right-click a door or a container to open its actions in the modern and custom profiles. If several objects overlap, choose one from the list. From the movement cursor in combat or in the classic profile, use `Alt` + right-click.

### Modern defaults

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

## First build on Windows

Use the supported Fallout 2 1.02d executable with RP 2.3.3, sfall 4.5.2 and the high-resolution patch. Install Git, PowerShell 7.3 or newer, Visual Studio 2022 or Build Tools with C++ for Win32 (v143) and a Windows SDK. Keep the project outside the game folder. The first dependency download needs GitHub access.

Run the following from the repository root in PowerShell. Substitute the directory containing your `fallout2.exe`. The first command checks your game and build tools without writing files.

```powershell
.\tools\Prepare-Refit.ps1 -Game 'D:\Games\Fallout2' -CheckOnly
.\tools\Prepare-Refit.ps1 -Game 'D:\Games\Fallout2'
```

- To bring over one save on the **first** build, append e.g. `-Slot SLOT03`. Choose an existing folder in `DATA\SAVEGAME`. It becomes `SLOT01` under Old saves in the copy. Omit the option to start with an empty list.
- [Setup](../tools/Prepare-Refit.ps1) fetches pinned [sfall](https://github.com/sfall-team/sfall/tree/82f6b04e3b9f3bbaa177fc66b1231dd8f7c25377) and [DirectX dependencies](https://github.com/NovaRain/DXSDK_Collection/tree/61827822ad945fac5acb3123ab00c378654bfcd7), creates the copy, builds `ddraw.dll`, installs it and runs tests. It leaves the game closed.
- In the private copy, Refit handles highlighting and inventory filters. The installer removes Inventory Filter and the early Refit script from that copy's load order. It enables extra saves and initially sets full party control. The original installation and its saves stay untouched.
- The default window is 1440 × 800. Use `-Width` and `-Height` on first setup or choose the resolution in game. To change it from outside the game, close the copy and run `.\tools\Set-Window.ps1 -Width 1280 -Height 720`.

### Updating and testing

Close the game in `.local\play` and run `.\tools\Prepare-Refit.ps1 -Offline`. This uses the cached dependencies and existing copy without importing the profile or saves again. Backups of files replaced by the installer go to `.local\install`.

```powershell
.\tests\Test-Package.ps1 -TestGame
.\tests\Test-Integration.ps1 -Profile play
```

The second command also creates the local bilingual review at `.local\visual\index.html`. These are controlled scenes drawn using the game's resources and Refit's renderer. The review, builds and game files stay local.

### Saves and limits

Keep backups before a long campaign. Back up `.local\play\DATA\SAVEGAME` and `.local\play\RefitRecords.ini` together. The latter tracks which saves the mod created. Unverified saves are treated as old saves and excluded from automatic overwrites. Refit preferences live in `RefitPrefs.ini`.

By default each playthrough keeps five quicksaves and ten autosaves. Only the oldest eligible save of the same type and playthrough rotates out. Manual saves stay separate. Continue selects the latest save of the active playthrough.

The game was tested on a Russian installation with both interface languages. A complete campaign, an independent English installation and other mod combinations remain unverified. Stealing, combat looting and certain scripted situations use the game's own interface. In supported views `F8` returns to the stock interface for that visit.

## Source

- [engine](../engine) contains Refit and its engine integration. [Build-Engine.ps1](../tools/Build-Engine.ps1) works on a separate source tree.
- [tests](../tests) covers input, behavior, layout, rendering and package contents.
- [src](../src) preserves the earlier script prototype. The default `play` build does not load it.

Refit source is distributed under [GPL-3.0-or-later](../LICENSE). Fallout 2, Restoration Project and third-party components retain their own terms. You need an installed copy of the game.
