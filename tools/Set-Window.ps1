#Requires -Version 7.0
[CmdletBinding()]
param(
    [ValidateSet('game','integration','native','play')][string]$Profile = 'play',
    [ValidateRange(800,3840)][int]$Width = 1440,
    [ValidateRange(480,2160)][int]$Height = 800
)
$ErrorActionPreference='Stop'
$base = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot "../.local/$Profile"))
if (Get-Process -Name fallout2 -ErrorAction SilentlyContinue | Where-Object Path -eq "$base\fallout2.exe") {
    throw "Close Fallout 2 in $base before changing the window."
}
$path = Join-Path $base f2_res.ini
$raw = [IO.File]::ReadAllText($path,[Text.Encoding]::Latin1)
# Reset Mash HRP's remembered maximized state. The native module sizes its own
# client at startup using the actual frame size and the current monitor.
foreach ($pair in @(@('SCR_WIDTH',$Width),@('SCR_HEIGHT',$Height),@('WIN_DATA',0),@('WINDOWED',1),@('SCALE_2X',0))) {
    $pat = '(?im)^'+$pair[0]+'=[^\r\n]*'
    if ($raw -notmatch $pat) { throw "Missing setting $($pair[0])" }
    $raw=$raw -replace $pat,($pair[0]+'='+$pair[1])
}
[IO.File]::WriteAllText($path,$raw,[Text.Encoding]::Latin1)
