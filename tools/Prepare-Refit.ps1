#Requires -Version 7.3
[CmdletBinding()]
param(
    [string]$Game,
    [ValidatePattern('^SLOT[0-9]{2,4}$')][string]$Slot,
    [ValidateRange(800,3840)][int]$Width=1440,
    [ValidateRange(480,2160)][int]$Height=800,
    [switch]$Offline,
    [switch]$CheckOnly
)
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot
$work=Join-Path $root '.local'
$copy=Join-Path $work 'play'
if ((Test-Path -LiteralPath $work) -and ((Get-Item -LiteralPath $work -Force).Attributes -band [IO.FileAttributes]::ReparsePoint)) {
    throw 'Use a local .local folder in this project.'
}
if ($Slot -and !$Game -and (!(Test-Path -LiteralPath $copy) -or $CheckOnly)) { throw 'Specify -Game when checking or importing a slot.' }
$existing=Test-Path -LiteralPath $copy
if (!$existing -or ($CheckOnly -and $Game)) {
    if (!$Game) { throw 'For the first copy specify -Game and optionally -Slot.' }
    $plan=@{Game=$Game;Profile='play';Width=$Width;Height=$Height}
    if ($Slot) { $plan.Slot=$Slot }
    & "$PSScriptRoot/New-TestGame.ps1" @plan -CheckOnly
} else {
    . "$PSScriptRoot/NativeFiles.ps1"
    $folder=Get-RefitProfile $root play
    if (!$CheckOnly -and (Get-Process -Name fallout2 -ErrorAction SilentlyContinue | Where-Object Path -eq "$folder\fallout2.exe")) {
        throw 'Close Fallout 2 in .local/play before updating it.'
    }
}
if (!(Get-Command git -CommandType Application -ErrorAction SilentlyContinue)) { throw 'Git for Windows is required.' }
$vswhere=Join-Path ([Environment]::GetFolderPath('ProgramFilesX86')) 'Microsoft Visual Studio/Installer/vswhere.exe'
if (!(Test-Path -LiteralPath $vswhere -PathType Leaf) -or !(& $vswhere -latest -version '[17,18)' -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath)) {
    throw 'Install Visual Studio 2022 or Build Tools with C++ for Win32.'
}
$sdk=Join-Path ([Environment]::GetFolderPath('ProgramFilesX86')) 'Windows Kits/10'
if (!(Get-ChildItem -LiteralPath "$sdk/Include" -Directory -ErrorAction SilentlyContinue | Where-Object {
    (Test-Path -LiteralPath "$($_.FullName)/um/Windows.h") -and
    (Test-Path -LiteralPath "$sdk/Lib/$($_.Name)/um/x86/user32.lib") -and
    (Test-Path -LiteralPath "$sdk/Lib/$($_.Name)/ucrt/x86/ucrt.lib")
})) { throw 'Install a Windows SDK with x86 libraries.' }
if ($CheckOnly) { Write-Host 'PASS  Game and build prerequisites. No downloads or changes made.'; return }
if (!(Test-Path "$work/sfall/sfall/ddraw.sln") -or !(Test-Path "$work/DXSDK/DXSDK_Jun2010/Lib/x86/dinput.lib")) {
    if ($Offline) { throw 'Missing pinned build dependencies. Run tools/Get-EngineSdk.ps1 once.' }
    & "$PSScriptRoot/Get-EngineSdk.ps1"
}
if (!$existing) {
    & "$PSScriptRoot/New-TestGame.ps1" @plan
} elseif ($Game -or $Slot) {
    Write-Host 'Reusing the existing copy. Profile, save slots and resolution have not been imported again.'
}
& "$PSScriptRoot/Build.ps1" -Profile play -TestGame
& "$root/tests/Test-Integration.ps1" -Profile play
Write-Host "Prepared .local/play, no game process started."
