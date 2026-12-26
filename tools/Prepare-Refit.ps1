#Requires -Version 7.0
[CmdletBinding()]
param(
    [string]$Game,
    [ValidatePattern('^SLOT[0-9]{2,4}$')][string]$Slot,
    [ValidateRange(800,3840)][int]$Width=1440,
    [ValidateRange(480,2160)][int]$Height=800,
    [switch]$Offline
)
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot
$work=Join-Path $root '.local'
$copy=Join-Path $work 'play'
if (!(Test-Path "$work/sfall/sfall/ddraw.sln") -or !(Test-Path "$work/DXSDK/DXSDK_Jun2010/Lib/x86/dinput.lib")) {
    if ($Offline) { throw 'Missing pinned build dependencies. Run tools/Get-EngineSdk.ps1 once.' }
    & "$PSScriptRoot/Get-EngineSdk.ps1"
}
if (!(Test-Path -LiteralPath $copy)) {
    if (!$Game) { throw 'For the first copy specify -Game and optionally -Slot.' }
    $plan=@{Game=$Game;Profile='play';Width=$Width;Height=$Height}
    if ($Slot) { $plan.Slot=$Slot }
    & "$PSScriptRoot/New-TestGame.ps1" @plan
} elseif ($Game -or $Slot) {
    Write-Host 'Reusing the existing copy. Profile, save slots and resolution have not been imported again.'
}
& "$PSScriptRoot/Build.ps1" -Profile play -TestGame
& "$root/tests/Test-Integration.ps1" -Profile play
Write-Host "Prepared .local/play, no game process started."
