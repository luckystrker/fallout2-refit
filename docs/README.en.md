![Fallout 2 Refit. A new interface for Fallout 2](media/guide-en.jpg)

<p align="center">
  <strong><a href="https://github.com/luckystrker/fallout2-refit/releases/download/1.0.1/Fallout2-Refit-Setup.exe">Download for Windows</a></strong> ·
  <a href="https://github.com/luckystrker/fallout2-refit/releases/tag/1.0.1">All 1.0.1 files</a> ·
  <a href="guide.en.md">Controls</a>
</p>

# Fallout 2 Refit

**A new interface for Fallout 2 with Restoration Project.** Found a rifle in a locker? Compare it with the weapon in your hand, choose who carries the loot and give the spare ammo to Sulik. When his turn comes, you decide what he does.

Refit draws its windows in the game using the original palette, bitmap fonts and item art. Character creation, traits, perks and automatic companion progression keep the original rules.

## Update to 1.0.1

Close the game and run the [new installer](https://github.com/luckystrker/fallout2-refit/releases/download/1.0.1/Fallout2-Refit-Setup.exe). If setup finds your copy, click **Update to 1.0.1**. For a portable copy, choose **Update Refit**, select the folder containing `Game` and `Recovery` or `Game` itself, then click **Check version**.

Your saves, preferences and mod order stay in place. Setup backs up the replaced files in `Recovery`. [Update preview](media/update-en.png) · [What changed](../CHANGELOG.md)

## First install

Start with your own Windows installation of **Fallout 2 1.02d** with **Restoration Project 2.3.3**, **sfall 4.5.2** and the **High Resolution Patch**. Setup checks the exact `fallout2.exe` build. Other RP and sfall combinations remain untested.

1. Close the game. Download [Fallout2-Refit-Setup.exe](https://github.com/luckystrker/fallout2-refit/releases/download/1.0.1/Fallout2-Refit-Setup.exe) and point it to your original `fallout2.exe`.
2. Select a **new or empty folder** outside the original game. Setup calculates the space required. The tested game with saves needed about 1.6 GiB.
3. Pick a language and window size. Import old saves if you want to continue a playthrough. Portable mode skips the desktop shortcut and Windows registration.
4. Click **Play**. Next time, use the shortcut or launch `Game\fallout2.exe`.

<details>
<summary>Setup preview and system requirements</summary>

![The installer shows separate source and destination folders](media/setup-en.png)

Setup runs on Windows with .NET Framework 4.8. A writable local folder with a short path and no symbolic links works without administrator access. The executable is unsigned. [SHA-256 checksums](https://github.com/luckystrker/fallout2-refit/releases/download/1.0.1/SHA256SUMS.txt) · [Setup details](../installer/README.md).

</details>

## Inventory and barter

![Equipment, item list and weapon comparison with English controls](media/inventory-en.png)

Press `I` and search with `Ctrl+F`. Equipment stays on the left, the list shows weight and quantity in the middle, and item details appear on the right. In a narrow window, press Space to inspect. Drag a weapon into your hand or bind an item to a quick slot.

| [Two packs](media/two-packs.png) | [Loot](media/loot.png) |
| --- | --- |
| ![Trading items with Sulik](media/two-packs.png) | ![Picking the recipient of an item](media/loot.png) |
| Choose a companion by portrait, then send one item, a stack or an exact amount. | Pick a recipient at the container. Every body or locker keeps its own list. |
| **[Dialogue](media/dialogue.png)** | **[Barter](media/barter.png)** |
| ![Conversation history](media/dialogue.png) | ![An offer and payment from party cash](media/barter.png) |
| Look back over the conversation before replying. | The protagonist sets prices. Cover the difference using party cash and review any overpayment before accepting. |

## Pip-Boy and maps

| [Quest journal](media/quests.png) | [Klamath](media/automap.png) |
| --- | --- |
| ![Quest list, filters and progress](media/quests.png) | ![An explored area with a list of exits and services](media/automap.png) |
| Press `P`, star a quest with `F` and filter the list to see your favorites. | Press `Tab` for the local map, Space to expand it or hold `M` for a quick look. |

On the world map, check the estimated travel time and fuel use before you leave. Encounters can change the journey. The journal only knows about past quest stages recorded in the save.

## Companions and combat

![Both hands, ammo, Sulik and the side-mounted skill slots](media/field-en.png)

The lower panel shows both hands, ammunition and action costs. Open `K` to drag a skill onto the right rail, or add an item from inventory. Press `Q` to fold the rail. The `1–0` keys stay active.

| [Skills](media/skills.png) | [Sulik](media/sulik.png) |
| --- | --- |
| ![Skill icons and quick slot assignments](media/skills.png) | ![Companion panel](media/sulik.png) |
| **[Tactical view](media/combat-en.png)** | **[Called shot](media/aim-en.png)** |
| ![Turn order and movement cost](media/combat-en.png) | ![Hit chances by body part](media/aim-en.png) |

Press `G` or use a portrait to issue orders. Take direct control of each companion on their turn. Hold `V` to inspect movement range, aim with the mouse or number keys and expand the combat log with `J`. The party can reload after combat. When multiple ammo types fit, you choose which one to use.

## Before your first playthrough

- **Language.** Press `Ctrl+L` or use the RU and EN buttons on the main menu. Refit translates its controls. Dialogue and item names retain their original language. Cyrillic needs compatible fonts. During search, `Tab` switches the input layout.
- **Saves.** Imported slots retain their numbers. Old saves are protected from automatic overwrites. Each playthrough starts with a limit of five quicksaves and ten autosaves. Back up `Game\DATA\SAVEGAME` and `Game\RefitRecords.ini` together.
- **Dialogue.** Under Interface → Dialogue text, Auto doubles the original font for speech, replies and history. You can set other labels separately.
- **Preferences.** Open `O` for scaling, camera and key bindings. `F1` lists the current controls. Stealing, looting during combat and certain scripted actions use the game's own windows.
- **Maintenance.** Run setup again for this folder to repair or remove Refit. Saves, settings and changed files remain in `Recovery` after removal. The original game stays separate.

Both interface languages were tested on a Russian installation. A full campaign and a separate English installation remain unverified. [Test results and limits in Russian](status.md).

## Project

[All controls](guide.en.md) · [Release notes](../CHANGELOG.md) · [Build from source](build.en.md) · [Russian guide](../README.md) · [Report a bug](https://github.com/luckystrker/fallout2-refit/issues/new)

Refit builds on [sfall 4.5.2](https://github.com/sfall-team/sfall/tree/82f6b04e3b9f3bbaa177fc66b1231dd8f7c25377). Refit code is licensed under [GPL-3.0-or-later](../LICENSE). [Corresponding source including modified sfall](https://github.com/luckystrker/fallout2-refit/releases/download/1.0.1/Fallout2-Refit-Source.zip) is available alongside setup. Fallout 2, Restoration Project and third-party components retain their own terms.
