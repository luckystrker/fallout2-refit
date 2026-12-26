#Requires -Version 7.0
[CmdletBinding()]
param([switch]$Live,[ValidateSet('play','native','integration')][string]$Profile='play')
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot
if ($Profile -in 'native','play') {
    if ($Live) { throw 'Use a separate manual game session for live checks. This suite runs offline.' }
    & "$PSScriptRoot/Test-Native.ps1" -Profile $Profile -TestGame
    & "$PSScriptRoot/Test-Visual.ps1" -Profile $Profile
    return
}
$base = Join-Path $root '.local/integration'
foreach ($script in Get-ChildItem "$root/tests","$root/tools" -Filter '*.ps1') {
    $errors = $null
    $null = [Management.Automation.Language.Parser]::ParseFile($script.FullName, [ref]$null, [ref]$errors)
    if ($errors) { throw $errors[0] }
}
& "$PSScriptRoot/Test-Package.ps1" -TestGame -Profile integration
$body = Get-Content "$root/build/gl_refit.ssl" -Raw -Encoding 1251
foreach ($script in Get-ChildItem "$root/src" -Filter '*.ssl') {
    $unit = (Get-Content $script.FullName -Raw).TrimEnd()
    if (!$body.Contains($unit)) { throw "Module missing or stale: $($script.Name)" }
}
$quests = @(Get-Content "$base/DATA/DATA/quests.txt" -Encoding 1251 | Where-Object { $_ -match '^\s*\d+\s*,' })
$places = @(Get-Content "$base/DATA/DATA/city.txt" -Encoding 1251 | Where-Object { $_ -match '^\s*world_pos\s*=' })
if (!$quests.Count -or [regex]::Matches($body, 'call register_quest\(').Count -ne $quests.Count) { throw 'Quest list mismatch' }
if (!$places.Count -or [regex]::Matches($body, 'call add_place\(').Count -ne $places.Count) { throw 'Map list mismatch' }
$expected = [regex]::Matches($body,'register_hook_proc\((\d+),') | ForEach-Object { [int]$_.Groups[1].Value }
if ($expected.Count -ne 9 -or (Compare-Object $expected @(0,5,9,10,19,20,27,29,31))) { throw 'Unexpected script subscriptions' }
$profile = Get-Content "$base/Refit.ini" -Raw
if ($profile -notmatch '(?m)^Auto=0\s*$') { throw 'Expected the default profile with managed saves off' }
$mods = Get-Content "$base/mods/sfall-mods.ini" -Raw -Encoding 1251
if ($mods -notmatch '(?ims)^\[CombatControl\][^\[]*?^Mode=2\b') { throw 'CombatControl mode' }
if ($mods -notmatch '(?ims)^\[Highlighting\][^\[]*?^CheckLOS=1\b') { throw 'Visibility check' }
Write-Host "PASS: modules, PowerShell syntax, $($quests.Count) quests, $($places.Count) locations, profile, event list"
if ($Live) {
    $log = Get-Item "$base/sfall-log.txt"
    $scriptTime = (Get-Item "$base/mods/Refit.dat/scripts/gl_refit.int").LastWriteTimeUtc
    if ($log.LastWriteTimeUtc -lt $scriptTime) { throw 'Log predates installation' }
    $seen = @()
    $loaded = @()
    foreach ($line in Get-Content -LiteralPath $log.FullName) {
        if ($line -match 'gl_refit\.int registered as hook ID (\d+)') { $seen += [int]$Matches[1] }
        if ($line -match '^\[Main\] Game loaded in:') { $loaded = $seen; $seen = @() }
    }
    if (!$loaded.Count -or (Compare-Object $expected $loaded)) { throw 'Last logged load did not register all Refit hooks' }
    if ($profile -match '(?m)^Engine=1\s*$') {
        $active = Get-Item "$base/RefitActive.ini"
        if ($active.LastWriteTimeUtc -lt $scriptTime -or (Get-Content $active.FullName -Raw) -notmatch '(?m)^Run=[1-9]\d*') {
            throw 'Expected a campaign marker written by this build'
        }
    }
    Write-Host 'PASS: last logged game load and sfall registrations'
}
