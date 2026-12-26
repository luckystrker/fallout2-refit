@echo off
setlocal DisableDelayedExpansion
rem The ready-to-play copy needs neither PowerShell 7 nor the build tools.
set "play=%~dp0.local\play"
if not exist "%play%\fallout2.exe" goto missing
if not exist "%play%\Refit.ini" goto missing
if not exist "%play%\ddraw.dll" goto missing
if not exist "%play%\data\SAVEGAME\" goto missing
if not exist "%play%\master.dat" goto missing
if not exist "%play%\critter.dat" goto missing
start "" /D "%play%" "%play%\fallout2.exe"
if errorlevel 1 goto failed
exit /b 0

:missing
echo The private game copy is incomplete.
echo See README.md for the initial setup with tools\Prepare-Refit.ps1.
goto stop

:failed
echo Cannot start the game in "%play%".
:stop
pause
exit /b 1
