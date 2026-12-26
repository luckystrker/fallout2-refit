#Requires -Version 7.0
[CmdletBinding()]
param(
    [string]$Compiler = $env:SSLC,
    [switch]$TestGame,
    [string]$Game,
    [ValidateSet('game','integration','native','play')][string]$Profile = 'play'
)
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot
if ($Profile -in 'native','play') {
    if ($TestGame -and $Game -and [IO.Path]::GetFullPath($Game) -ne [IO.Path]::GetFullPath("$root/.local/$Profile")) {
        throw 'Install is only supported in a project test copy.'
    }
    & "$PSScriptRoot/Build-Engine.ps1" -Profile $Profile -Install:$TestGame
    return
}
# The historic script prototype is restricted to isolated, explicitly requested comparison profiles.
if (!$Compiler) { $Compiler = (Get-Command sslc.exe -ErrorAction Stop).Source }
$Compiler = (Resolve-Path -LiteralPath $Compiler).Path
$stage = Join-Path $root 'build'
$dest = Join-Path $stage 'mods/Refit.dat/scripts'
New-Item -ItemType Directory -Force -Path $dest | Out-Null
# The Russian localization reads single-byte strings. Fail rather than emit '?'.
$encoding = [Text.Encoding]::GetEncoding(1251, [Text.EncoderFallback]::ExceptionFallback, [Text.DecoderFallback]::ExceptionFallback)
if (!$Game) { $Game = Join-Path $root ".local/$Profile" }
if ($TestGame -and [IO.Path]::GetFullPath($Game) -ne [IO.Path]::GetFullPath("$root/.local/$Profile")) {
    throw 'Install is only supported in a project test copy.'
}
$catalog = Join-Path $Game 'DATA/DATA/quests.txt'
if (!(Test-Path -LiteralPath $catalog)) { throw 'Use -Game with the RP installation or create a test copy.' }
$matchesFound = foreach ($line in Get-Content -LiteralPath $catalog -Encoding 1251) {
    if ($line -match '^\s*(\d+)\s*,\s*(\d+)\s*,\s*(\d+)\s*,\s*(-?\d+)\s*,\s*(-?\d+)') {
        '    call register_quest(' + (($Matches[1,2,3,4,5] | ForEach-Object { [int]$_ }) -join ',') + ');'
    } elseif ($line -match '^\s*\d') { throw "Unknown quest format: $line" }
}
if (!$matchesFound) { throw 'Empty quest table' }
Write-Host "$($matchesFound.Count) RP quest entries"
$places = foreach ($line in Get-Content -LiteralPath "$Game/DATA/DATA/city.txt" -Encoding 1251) {
    if ($line -match '^\s*\[Area\s+(\d+)\]') { $town = [int]$Matches[1] }
    if ($line -match '^\s*world_pos\s*=\s*(\d+)\s*,\s*(\d+)') {
        "    call add_place($town,$($Matches[1]),$($Matches[2]));"
    }
}
if (!$places) { throw 'No RP world map locations' }
Write-Host "$($places.Count) world map locations"
$files = @('gl_refit','ui','inventory','transactions','pipboy','field','system','interaction','runtime')
$parts = foreach ($file in $files) { Get-Content -Raw -Encoding UTF8 -LiteralPath "$root/src/$file.ssl" }
$parts += "procedure init_quests begin" + [Environment]::NewLine + (($matchesFound + $places) -join [Environment]::NewLine) + [Environment]::NewLine + "end" + [Environment]::NewLine
$body = $parts[1..($parts.Length-1)] -join [Environment]::NewLine
$forward = [regex]::Matches($body,'(?m)^(procedure \w+(?:\([^\r\n]*?\))?) begin\r?$') | ForEach-Object { $_.Groups[1].Value + ';' }
$code = ($parts[0],($forward -join [Environment]::NewLine),$body) -join [Environment]::NewLine
[IO.File]::WriteAllText("$stage/gl_refit.ssl", $code, $encoding)
Push-Location $stage
try {
    $output = 'gl_refit-' + [guid]::NewGuid().ToString('N') + '.int'
    & $Compiler -q -p -s -O1 gl_refit.ssl -o $output
    if ($LASTEXITCODE -ne 0 -or !(Test-Path $output) -or (Get-Item $output).Length -lt 100) {
        throw 'SSLC failed. No files installed.'
    }
    Move-Item -Force -LiteralPath $output -Destination "$dest/gl_refit.int"
} finally { Pop-Location }
if ($TestGame) {
    $mods = Join-Path $Game 'mods'
    if (!(Test-Path "$mods/../fallout2.exe")) { throw 'Run New-TestGame.ps1 first' }
    New-Item -ItemType Directory -Force -Path "$mods/Refit.dat/scripts" | Out-Null
    & "$root/tools/Set-Profile.ps1" -Profile $Profile
    Copy-Item -LiteralPath "$dest/gl_refit.int" -Destination "$mods/Refit.dat/scripts/gl_refit.int" -Force
    $order = Join-Path $mods 'mods_order.txt'
    if (!(Test-Path $order) -or !(Select-String -LiteralPath $order -Pattern '^\s*Refit\.dat\s*$' -Quiet)) {
        [IO.File]::AppendAllText($order, "`r`nRefit.dat`r`n", [Text.Encoding]::ASCII)
    }
}
Get-Item -LiteralPath "$dest/gl_refit.int" | Select-Object FullName,Length
