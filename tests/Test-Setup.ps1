#Requires -Version 7.3
# Run after tools/Build.ps1. All game writes are confined to a new test directory.
[CmdletBinding()]
param([Parameter(Mandatory)][string]$Game, [switch]$Full, [string]$PreviousSetup)
$ErrorActionPreference = 'Stop'
if ($PreviousSetup) {
    if (!$Full) { throw 'Use -Full to test migration from an earlier installer.' }
    $PreviousSetup = (Resolve-Path -LiteralPath $PreviousSetup).Path
    if ((Get-FileHash -LiteralPath $PreviousSetup).Hash -ne '4C8D9A9BBD4B9ECA837FF3B170D66FAE086B407E8B68CFA78856CF301FBE7904') {
        throw 'Expected the original Refit v0.1.0 release installer.'
    }
}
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
function Invoke-RefitSetupCheck([string]$Options,[int]$Expected = 0,[string]$Program = $exe) {
    $script:run++
    $output = "$logs\$script:run"
    $p = Start-Process -FilePath $Program -WindowStyle Hidden -PassThru -Wait -ArgumentList $Options -RedirectStandardOutput "$output.out" -RedirectStandardError "$output.err"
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
Invoke-RefitSetupCheck "--update $target" 1
Invoke-RefitSetupCheck "--update $target --import-saves" 2
if ($PreviousSetup) {
    Invoke-RefitSetupCheck "--install $opts" -Program $PreviousSetup
    if ((Split-Path $folder) -ne $work -or (Get-Content -LiteralPath "$copy/Refit.install")[4] -ne '0.1.0') {
        throw 'Expected a disposable 0.1.0 installation'
    }
    # Make the old copy look like a playthrough with custom settings and an extra mod.
    [IO.File]::AppendAllText("$copy/RefitPrefs.ini","SpeechScale=4" + [Environment]::NewLine)
    [IO.File]::WriteAllText("$copy/RefitRecords.ini","[Records]" + [Environment]::NewLine + "Run=421")
    [IO.File]::WriteAllText("$copy/mods/TestMod.dat","user mod")
    [IO.File]::AppendAllText("$copy/mods/mods_order.txt",[Environment]::NewLine + 'TestMod.dat')
    function Get-RefitOtherFiles {
        foreach ($file in Get-ChildItem -LiteralPath $copy -File -Recurse -Force | Sort-Object FullName) {
            $name = [IO.Path]::GetRelativePath($copy,$file.FullName)
            if ($name -in 'ddraw.dll','Refit.install') { continue }
            "$name $((Get-FileHash -LiteralPath $file.FullName).Hash) $($file.LastWriteTimeUtc.Ticks) $($file.Attributes)"
        }
    }
    $keep = @(Get-RefitOtherFiles)
    $former = (Get-FileHash -LiteralPath "$copy/ddraw.dll").Hash
    $manifest = (Get-FileHash -LiteralPath "$copy/Refit.install").Hash
    $oldId = (Get-Content -LiteralPath "$copy/Refit.install")[3]
    $version = (Get-Content -LiteralPath "$project/VERSION" -Raw).Trim()
    Invoke-RefitSetupCheck "--repair $target" 1
    Invoke-RefitSetupCheck ('--update --ru --to "' + $copy + '"')
    $record = Get-Content -LiteralPath "$copy/Refit.install"
    if ($record[4] -ne $version -or $record[3] -ne $oldId -or $record[5] -ne 'portable') { throw 'Wrong updated receipt' }
    $snap = @(Get-ChildItem -LiteralPath "$folder/Recovery" -Directory -Filter '*-update')
    if ($snap.Count -ne 1 -or (Get-FileHash -LiteralPath "$($snap[0].FullName)/before/ddraw.dll").Hash -ne $former -or
        (Get-FileHash -LiteralPath "$($snap[0].FullName)/before/Refit.install").Hash -ne $manifest) { throw 'Missing backup' }
    if (Compare-Object -ReferenceObject $keep -DifferenceObject @(Get-RefitOtherFiles) -CaseSensitive) {
        throw 'Update touched files other than ddraw.dll and Refit.install'
    }
    Invoke-RefitSetupCheck "--repair $target" 1 -Program $PreviousSetup
    Write-Host "Verified 0.1.0 -> $version. Kept all $($keep.Count) other files, timestamps and attributes."
} else {
    Invoke-RefitSetupCheck "--install $opts"
}
$beforeNoOp = (Get-FileHash -LiteralPath "$copy/Refit.install").Hash
$recoveryCount = @(Get-ChildItem -LiteralPath "$folder/Recovery" -Force).Count
Invoke-RefitSetupCheck "--update --en $target"
if ($beforeNoOp -ne (Get-FileHash -LiteralPath "$copy/Refit.install").Hash -or
    $recoveryCount -ne @(Get-ChildItem -LiteralPath "$folder/Recovery" -Force).Count) { throw 'Repeated update made changes' }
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
