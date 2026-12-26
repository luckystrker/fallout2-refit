#Requires -Version 7.0
[CmdletBinding()]
param([ValidateSet('game','integration','native','play')][string]$Profile = 'play')
$ErrorActionPreference = 'Stop'
if ($Profile -in 'play','native') {
    & "$PSScriptRoot/Install-Native.ps1" -Profile $Profile
    return
}
$base = Join-Path (Split-Path $PSScriptRoot) ".local/$Profile"
if (!(Test-Path -LiteralPath "$base/fallout2.exe")) { throw 'Missing test game' }
$engine = (Get-FileHash "$base/fallout2.exe").Hash -eq '048684F802B05859E2B160FA358BE1B99075BF31B49A312A536645581AA16B5F' -and
    (Get-Item "$base/ddraw.dll").VersionInfo.FileVersion -eq '4.5.2' -and
    (Select-String -LiteralPath "$base/ddraw.ini" -Pattern '^AllowUnsafeScripting=1\s*$' -Quiet)
# Do not enable native engine calls on another executable or change script permissions.
$file = "$base/mods/sfall-mods.ini"
$ini = [IO.File]::ReadAllText($file,[Text.Encoding]::Latin1)
foreach ($pair in @(@('CombatControl','Mode',2),@('Highlighting','Corpses',1),@('Highlighting','Containers',1),@('Highlighting','CheckLOS',1))) {
    $pat = '(?ims)(^\[' + $pair[0] + '\][^\[]*?^' + $pair[1] + '=)\d+'
    if ($ini -notmatch $pat) { throw "Missing key $($pair[1]) in $file" }
    $ini = $ini -replace $pat,('$'+'{1}'+$pair[2])
}
[IO.File]::WriteAllText($file,$ini,[Text.Encoding]::Latin1)
@('[Profile]',"Engine=$([int]$engine)",'Auto=0',"Native=$([int]($Profile -in @('native','play')))") | Set-Content "$base/Refit.ini" -Encoding ascii
& "$PSScriptRoot/Save-Index.ps1" -Profile $Profile
Write-Host "Native engine integration: $engine"
