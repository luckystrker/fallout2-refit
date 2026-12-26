#Requires -Version 7.0
[CmdletBinding()]
param([switch]$TestGame,[ValidateSet('game','integration','native','play')][string]$Profile='play')
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot
if ($Profile -in 'native','play') {
    & "$PSScriptRoot/Test-Native.ps1" -Profile $Profile -TestGame:$TestGame
    return
}
$relative = 'mods/Refit.dat/scripts/gl_refit.int'
$binary = "$root/build/$relative"
$files = @(Get-ChildItem -LiteralPath "$root/build/mods" -Recurse -File -Force)
if ($files.Count -ne 1 -or $files[0].FullName -ne [IO.Path]::GetFullPath($binary)) {
    throw 'Expected only the Refit script in build/mods.'
}
$bytes = [IO.File]::ReadAllBytes($binary)
$strings = [Text.Encoding]::GetEncoding(1251).GetString($bytes)
foreach ($token in 'rftlist','rftcard','ОСМОТР','Баз. цена','art_frame_data','ЗАДАНИЯ','НАСТРОЙКИ','rftside','rfthud','RefitIndex.ini','refit.v2','Торговля'.ToUpperInvariant(),'ОБЫСК','Перенести','ГОРОДА') {
    if (!$strings.Contains($token)) { throw "Missing compiled string: $token" }
}
if ($TestGame) {
    $game = "$root/.local/$Profile"
    if ((Get-FileHash $binary).Hash -ne (Get-FileHash "$game/$relative").Hash) {
        throw 'The installed test script differs from the build.'
    }
    $entries = @(Get-Content "$game/mods/mods_order.txt" | Where-Object { $_ -match '^\s*Refit\.dat\s*$' })
    if ($entries.Count -ne 1) { throw 'Expected one Refit.dat entry in mods_order.txt.' }
}
Write-Output "Package OK ($($bytes.Length) bytes)"
