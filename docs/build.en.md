# Building Refit on Windows

[Player download](README.en.md) · [Русский](build.md)

## Release source bundle

[Fallout2-Refit-Source.zip](https://github.com/luckystrker/fallout2-refit/releases/download/1.0.1/Fallout2-Refit-Source.zip) includes the integrated sfall source tree in `patched/sfall`. For an offline build, use Visual Studio 2022 with C++ for Win32, Windows SDK, Roslyn, .NET Framework 4.8, PowerShell 7.3+ and a prepared DirectX SDK. The `Lib\x86` folder needs `dinput.lib` and `ddraw.lib` alongside `d3dx9.lib`. The standard [Get-EngineSdk.ps1](../tools/Get-EngineSdk.ps1) prepares that tree during a normal checkout build.

```powershell
.\tools\Build-FromArchive.ps1 -Sdk 'D:\SDK\DXSDK_Jun2010'
```

This produces the DLL and `build\release\Fallout2-Refit-Setup.exe` without a game installation. `patched/BUILD.txt` records the source revisions and original hashes. Compiler versions, timestamps and build paths can affect the hashes of locally built binaries.

## Git checkout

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

### Setup and distribution

Install the Roslyn compiler as part of Visual Studio Build Tools. The wizard uses the prebuilt resources in [installer/art](../installer/art). To export them again after editing the SVG illustrations, run `python tools/Export-Art.py` on Windows with Pillow, NumPy, resvg-py and the Bahnschrift font. This step is optional.

```powershell
.\tools\Build-Setup.ps1
.\tests\Test-Slots.ps1
.\tests\Test-Setup.ps1 -Game 'D:\Games\Fallout2' -Full
```

The full check installs a portable copy in a fresh directory under `.local\setup-tests`, exercises repair and removes the copy through the installer. Backups including imported saves stay in the test directory. The shortcut test uses a build-local file and a temporary current-user key, cleaned up at the end of the test.

To test an upgrade, add `-PreviousSetup 'D:\Downloads\0.1.0\Fallout2-Refit-Setup.exe'` to the full check. The test verifies the installer against the published 0.1.0 checksum, installs that version, updates it and compares every other game file, timestamp and attribute.

For packaging, compile setup. Run `.\tools\New-Release.ps1` in a clean checkout. It checks the embedded payload and creates the source archive and `SHA256SUMS.txt`. Publishing is separate.

## Source


- [engine](../engine) contains Refit and its engine integration. [Build-Engine.ps1](../tools/Build-Engine.ps1) works on a separate source tree.
- [tests](../tests) covers input, behavior, layout, rendering and package contents.
- [src](../src) preserves the earlier script prototype. The default `play` build does not load it.

Refit source is distributed under [GPL-3.0-or-later](../LICENSE). Fallout 2, Restoration Project and third-party components retain their own terms. You need an installed copy of the game.
