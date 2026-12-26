#Requires -Version 7.0
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Game,
    [ValidateSet('game','integration','native','play')][string]$Profile = 'play',
    [ValidatePattern('^SLOT[0-9]{2,4}$')][string]$Slot,
    [ValidateRange(800,3840)][int]$Width = 1440,
    [ValidateRange(480,2160)][int]$Height = 800
)
$ErrorActionPreference = 'Stop'
$source = (Resolve-Path -LiteralPath $Game).Path
$target = Join-Path $PSScriptRoot "..\.local\$Profile" | ForEach-Object { [IO.Path]::GetFullPath($_) }
if (Test-Path -LiteralPath $target) { throw "Existing test game left intact: $target" }
foreach ($entry in 'fallout2.exe','ddraw.dll','ddraw.ini','fallout2.cfg','f2_res.ini','sfall.dat','master.dat','critter.dat','DATA','mods') {
    if (!(Test-Path -LiteralPath (Join-Path $source $entry))) { throw "Missing $entry" }
}
if ($Slot -and !(Test-Path -LiteralPath "$source\DATA\SAVEGAME\$Slot\SAVE.DAT")) { throw "Invalid slot" }
if ($target.StartsWith($source + '\',[StringComparison]::OrdinalIgnoreCase)) { throw 'Choose a separate project outside the game.' }
New-Item -ItemType Directory -Path $target | Out-Null
Copy-Item -LiteralPath "$source\fallout2.exe" -Destination $target
Get-ChildItem -LiteralPath $source -File | Where-Object Extension -in '.ini','.cfg','.dll','.dat' |
    Where-Object Name -NotLike 'unins*' | Copy-Item -Destination $target
foreach ($folder in 'DATA','mods','Appearance') {
    if (Test-Path -LiteralPath "$source\$folder") {
        robocopy "$source\$folder" "$target\$folder" /E /XD SAVEGAME /XJ /R:0 /W:0 /NFL /NDL /NP /NJH /NJS
        if ($LASTEXITCODE -ge 8) { throw "Failed to copy $folder" }
    }
}
New-Item -ItemType Directory -Path "$target\DATA\SAVEGAME" | Out-Null
if ($Slot) { Copy-Item -LiteralPath "$source\DATA\SAVEGAME\$Slot" -Destination "$target\DATA\SAVEGAME\SLOT01" -Recurse }
function Set-TestValue($File, $Key, $Value) {
    $path = Join-Path $target $File
    $raw = [IO.File]::ReadAllText($path, [Text.Encoding]::Latin1)
    $pattern = '(?im)^' + [regex]::Escape($Key) + '=[^\r\n]*'
    if ($raw -notmatch $pattern) { throw "Missing setting $Key" }
    [IO.File]::WriteAllText($path, ($raw -replace $pattern, "$Key=$Value"), [Text.Encoding]::Latin1)
}
Set-TestValue f2_res.ini UAC_AWARE 0
& "$PSScriptRoot/Set-Window.ps1" -Profile $Profile -Width $Width -Height $Height
Set-TestValue ddraw.ini SkipOpeningMovies 1
if ($Profile -eq 'play') {
    Set-TestValue f2_res.ini IFACE_BAR_WIDTH 640
    Set-TestValue f2_res.ini IFACE_BAR_SIDE_ART 0
}
# Absolute paths from the source profile must not direct saves back to the original.
Set-TestValue fallout2.cfg master_patches data
Set-TestValue fallout2.cfg critter_patches data
Set-TestValue fallout2.cfg master_dat master.dat
Set-TestValue fallout2.cfg critter_dat critter.dat
if ($Profile -ne 'play') { Set-TestValue fallout2.cfg master_volume 0 }
Write-Output "Test copy: $target"
