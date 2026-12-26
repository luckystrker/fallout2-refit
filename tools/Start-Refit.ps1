#Requires -Version 7.0
[CmdletBinding()]
param(
    [ValidateSet('play','native','integration')][string]$Profile = 'play',
    [switch]$ManagedSaves,
    [switch]$Resume,
    [ValidateRange(1,30)][int]$AutoLimit=10,
    [ValidateRange(1,15)][int]$QuickLimit=5
)
$ErrorActionPreference = 'Stop'
if ($Profile -in 'play','native') {
    . "$PSScriptRoot/NativeFiles.ps1"
    $root = Split-Path $PSScriptRoot
    $base = Get-RefitProfile $root $Profile
    if ($ManagedSaves -or $Resume) { throw 'Use the in-game save settings and Continue in native profiles.' }
    $pending = @(& "$PSScriptRoot/Install-Native.ps1" -Profile $Profile -CheckOnly)
    if ($pending.Count) { throw 'The local copy needs tools/Build.ps1 -TestGame' }
    Start-Process -WindowStyle Normal -FilePath "$base/fallout2.exe" -WorkingDirectory $base
    return
}
$base = Join-Path (Split-Path $PSScriptRoot) '.local/integration'
$saveDir = Join-Path $base 'DATA/SAVEGAME'
if (Get-Process -Name fallout2 -ErrorAction SilentlyContinue) { throw 'Fallout is already running' }
if (!(Test-Path "$base/mods/Refit.dat/scripts/gl_refit.int")) { throw 'Build with -TestGame first' }
& "$PSScriptRoot/Save-Index.ps1" -Resume:$Resume
if (!$ManagedSaves) {
    Start-Process -WindowStyle Normal -FilePath "$base/fallout2.exe" -WorkingDirectory $base
    return
}
. "$PSScriptRoot/SlotPolicy.ps1"
$manifest = "$base/RefitManaged.json"
$owned = @{}
if (Test-Path $manifest) { $owned = Get-Content $manifest -Raw | ConvertFrom-Json -AsHashtable }
$profile = [IO.File]::ReadAllText("$base/Refit.ini")
$cfg = "$base/ddraw.ini"
$ini = [IO.File]::ReadAllText($cfg,[Text.Encoding]::Latin1)
if ($profile -notmatch 'Engine=1' -or $ini -notmatch '(?m)^ExtraSaveSlots=1' -or $ini -match '(?m)^AutoQuickSave=') {
    throw 'Requires the isolated RP 2.3.3 profile without an existing quick-save override'
}
# The engine reserves a fallback page while the monitored run is active.
if (991..1000 | Where-Object { Test-Path "$saveDir/SLOT$_" }) { throw 'Fallback page already occupied' }
$request = "$base/RefitRequest.ini"
$reply = "$base/RefitRun.ini"
@('[Save]','Run=0','Slot=0') | Set-Content $request -Encoding ascii
$run = 0
$dirty = $true
$pending = 0
$receipt = 0
$policy = @{}
$session = $null
try {
    $profile.Replace('Auto=0','Auto=1') | Set-Content "$base/Refit.ini" -Encoding ascii
    $updated = $ini.Replace('[Misc]',("[Misc]"+[Environment]::NewLine+"AutoQuickSave=1"+[Environment]::NewLine+"AutoQuickSavePage=99"))
    [IO.File]::WriteAllText($cfg,$updated,[Text.Encoding]::Latin1)
    $session = Start-Process -WindowStyle Normal -FilePath "$base/fallout2.exe" -WorkingDirectory $base -PassThru
    while (!$session.WaitForExit(400)) {
        $msg = Get-Content $request -Raw
        if ($msg -notmatch '(?m)^Run=(\d+)') { continue }
        $id = [int]$Matches[1]
        if (!$id) { continue }
        if ($id -ne $run) { $dirty = $true; $run = $id }
        if (!$pending -and $msg -match '(?m)^Slot=([1-9]\d*)') {
            $pending = [int]$Matches[1]
            if ($msg -notmatch '(?m)^Kind=([23])') { throw 'Unknown save class' }
            $kind = [int]$Matches[1]
            if ($policy[$kind] -ne $pending) { throw 'Unexpected save slot' }
            $receipt = [DateTime]::UtcNow
            $stable = 0
        }
        if ($pending) {
            $file = Get-Item -LiteralPath "$saveDir/SLOT$pending/SAVE.DAT" -ErrorAction SilentlyContinue
            if ($file -and $file.Length -gt 16131 -and $file.LastWriteTimeUtc -ge $receipt.AddSeconds(-2)) {
                if ($stable -eq $file.LastWriteTimeUtc.Ticks) {
                    $stream = $file.OpenRead()
                    try {
                        $header = [byte[]]::new(66)
                        $null = $stream.Read($header,0,66)
                        $auto = [Text.Encoding]::ASCII.GetString($header,61,5) -eq 'AUTO:'
                    } finally { $stream.Dispose() }
                    if (!$auto) { throw 'Unexpected slot type, refusing to manage this file' }
                    $owned["$pending"] = @{ Run=$run; Type=$kind; Stamp=$stable; Hash=(Get-FileHash $file.FullName).Hash }
                    $owned | ConvertTo-Json -Depth 4 | Set-Content $manifest -Encoding utf8NoBOM
                    @('[Save]',"Run=$run",'Slot=0') | Set-Content $request -Encoding ascii
                    & "$PSScriptRoot/Save-Index.ps1"
                    $pending = 0
                    $dirty = $true
                } else { $stable = $file.LastWriteTimeUtc.Ticks }
            }
            if ($pending -and ([DateTime]::UtcNow-$receipt).TotalSeconds -gt 20) { throw 'Save acknowledgement timed out' }
            continue
        }
        if ($dirty) {
            $policy = Get-RefitSlots -Root $saveDir -Catalogue $owned -Run $run -QuickLimit $QuickLimit -AutoLimit $AutoLimit
            $dirty = $false
        }
        foreach ($n in 2,3) {
            $candidate = $policy[$n]
            if ($candidate -and (Test-Path "$saveDir/SLOT$candidate") -and !(Test-RefitSlot $saveDir $owned $candidate $run $n)) {
                $dirty = $true
                $policy[$n] = 0
            }
        }
        $beat = [Math]::Truncate([Environment]::TickCount/1000)
        @('[Session]',"Run=$run","Beat=$beat","Auto=$($policy[3])","Quick=$($policy[2])") | Set-Content $reply -Encoding ascii
    }
} finally {
    @('[Session]','Run=0','Beat=0','Auto=0','Quick=0') | Set-Content $reply -Encoding ascii
    [IO.File]::WriteAllText($cfg,$ini,[Text.Encoding]::Latin1)
    [IO.File]::WriteAllText("$base/Refit.ini",$profile,[Text.Encoding]::ASCII)
    & "$PSScriptRoot/Save-Index.ps1"
}
