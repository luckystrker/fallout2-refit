#Requires -Version 7.3
# Run after tools/Build.ps1. All game writes are confined to a new test directory.
[CmdletBinding()]
param([Parameter(Mandatory)][string]$Game, [switch]$Full)
$ErrorActionPreference = 'Stop'
$project = Split-Path $PSScriptRoot
$original = (Resolve-Path -LiteralPath $Game).Path
& "$project/tools/Build-Setup.ps1" -TestBuild
& "$project/build/setup/SetupChecks.exe" $original
if ($LASTEXITCODE) { throw "Setup component tests failed ($LASTEXITCODE)" }
& "$project/tools/Build-Setup.ps1"
if (!$Full) { return }

$exe = "$project/build/release/Fallout2-Refit-Setup.exe"
$work = [IO.Path]::GetFullPath("$project/.local/setup-tests")
$id = [guid]::NewGuid().ToString('N').Substring(0,10)
$folder = Join-Path $work "Refit $id"
$copy = Join-Path $folder Game
$logs = Join-Path $work "output-$id"
$null = [IO.Directory]::CreateDirectory($logs)
if ((Test-Path -LiteralPath $folder) -or $folder.Contains('"')) { throw 'Expected a fresh target' }
$script:run = 0
function Invoke-RefitSetupCheck([string]$Options,[int]$Expected = 0) {
    $script:run++
    $output = "$logs\$script:run"
    $p = Start-Process -FilePath $exe -WindowStyle Hidden -PassThru -Wait -ArgumentList $Options -RedirectStandardOutput "$output.out" -RedirectStandardError "$output.err"
    if ($p.ExitCode -ne $Expected) {
        Get-Content -LiteralPath "$output.err","$output.out" | Write-Host
        throw "Setup returned $($p.ExitCode), expected $Expected for $Options"
    }
}
function Get-RefitSlotInventory([string]$Base) {
    $baseDir = Join-Path $Base 'DATA/SAVEGAME'
    if (!(Test-Path -LiteralPath $baseDir)) { return }
    foreach ($slot in Get-ChildItem -LiteralPath $baseDir -Force -Directory | Where-Object Name -Match '^SLOT[0-9]+$' | Sort-Object Name) {
        foreach ($f in Get-ChildItem -LiteralPath $slot.FullName -File -Force -Recurse | Sort-Object FullName) {
            $rel = [IO.Path]::GetRelativePath($baseDir,$f.FullName)
            "$rel $((Get-FileHash -LiteralPath $f.FullName).Hash) $($f.LastWriteTimeUtc.Ticks)"
        }
    }
}
function Assert-RefitSameSlots([string]$Root) {
    $actual = @(Get-RefitSlotInventory $Root)
    if ($actual.Count -ne $script:before.Count -or ($actual.Count -and (Compare-Object $script:before $actual -CaseSensitive))) {
        throw "Different save files or timestamps in $Root."
    }
}
function Assert-RefitPrototypes([string]$Root) {
    $src = Join-Path $original 'DATA/PROTO'
    $dest = Join-Path $Root 'DATA/PROTO'
    $list = @(Get-ChildItem -LiteralPath $src -Recurse -Filter '*.pro' -File -Force)
    if (!$list.Count) { throw 'Test requires a Restoration Project installation with external prototypes' }
    foreach ($proto in $list) {
        $path = Join-Path $dest ([IO.Path]::GetRelativePath($src,$proto.FullName))
        if (!(Get-Item -LiteralPath $path).IsReadOnly -or (Get-FileHash -LiteralPath $path).Hash -ne (Get-FileHash -LiteralPath $proto.FullName).Hash) {
            throw "Incorrect prototype or read-only flag in $path"
        }
    }
    Write-Host "Protected $($list.Count) RP prototypes."
}
$from = '--game "' + $original + '"'
$target = '--to "' + $folder + '"'
$opts = "$from $target --portable --language en --size 1280x720 --import-saves"
Invoke-RefitSetupCheck "--check $opts"
if (Test-Path -LiteralPath $folder) { throw 'Check created a folder' }
$script:before = @(Get-RefitSlotInventory $original)
Invoke-RefitSetupCheck "--install $opts"
Assert-RefitSameSlots $copy
Assert-RefitPrototypes $copy
Invoke-RefitSetupCheck "--install $opts" 1
if ((Get-Content -LiteralPath "$copy/RefitPrefs.ini" -Raw) -notmatch 'InterfaceLanguage=2') { throw 'Expected English' }
if ((Get-Content -LiteralPath "$copy/f2_res.ini" -Raw -Encoding Latin1) -notmatch 'SCR_WIDTH=1280') { throw 'Unexpected HRP width' }
if ((Get-Content -LiteralPath "$copy/fallout2.cfg" -Raw -Encoding Latin1) -notmatch '(?im)^master_patches=data\s*$') { throw 'Unexpected data folder' }
if ((Get-Content -LiteralPath "$copy/mods/mods_order.txt" -Raw -Encoding Latin1) -match '(?im)^\s*(Refit|InventoryFilter)\.dat') { throw 'Conflicting mods' }
$lib = (Get-FileHash -LiteralPath "$project/build/native/ddraw.dll").Hash
if ((Get-FileHash -LiteralPath "$copy/ddraw.dll").Hash -ne $lib) { throw 'Unexpected payload' }
$pref = (Get-FileHash -LiteralPath "$copy/RefitPrefs.ini").Hash
# Only damage the freshly installed disposable copy. Test recovery of a changed DLL and config.
if (!(Test-Path -LiteralPath "$copy/Refit.install") -or (Split-Path $folder) -ne $work) { throw 'Test ownership failure' }
[IO.File]::WriteAllText("$copy/ddraw.dll",'test for repair')
[IO.File]::WriteAllText("$copy/Refit.ini","[Profile]" + [Environment]::NewLine + 'Native=0')
[IO.File]::WriteAllText("$copy/extra.txt","keep")
Invoke-RefitSetupCheck "--repair $target"
if ((Get-FileHash -LiteralPath "$copy/ddraw.dll").Hash -ne $lib) { throw 'Repair did not restore payload' }
if ((Get-FileHash -LiteralPath "$copy/RefitPrefs.ini").Hash -ne $pref) { throw 'Changed preferences' }
if ((Get-Content -LiteralPath "$copy/Refit.ini" -Raw) -notmatch 'Native=1') { throw 'Repair did not enable the UI' }
Invoke-RefitSetupCheck "--repair $target"
if (@(Get-ChildItem -LiteralPath "$folder/Recovery" -Directory -Filter '*-repair').Count -ne 1) { throw 'Non-idempotent repair' }
Assert-RefitSameSlots $copy
[IO.File]::WriteAllText("$copy/sfall.dat","modified by the setup test")
Invoke-RefitSetupCheck "--uninstall $target"
$old = (Get-ChildItem -LiteralPath "$folder/Recovery" -Directory -Filter '*-remove').FullName
if (!$old -or (Test-Path -LiteralPath $copy) -or (Test-Path -LiteralPath "$old/fallout2.exe") -or (Test-Path -LiteralPath "$old/master.dat")) { throw 'Incomplete removal' }
if ((Get-Content -LiteralPath "$old/extra.txt" -Raw) -ne 'keep' -or (Get-Content -LiteralPath "$old/sfall.dat" -Raw) -ne 'modified by the setup test') { throw 'Lost user content' }
if ((Get-FileHash -LiteralPath "$old/RefitPrefs.ini").Hash -ne $pref) { throw 'Lost settings' }
Assert-RefitSameSlots $old
Assert-RefitSameSlots $original
Invoke-RefitSetupCheck "--uninstall $target" 1
Invoke-RefitSetupCheck "--check $opts"
Write-Host "Verified EXE, repair, removal and preservation of $($script:before.Count) slot files. Evidence in $folder."
