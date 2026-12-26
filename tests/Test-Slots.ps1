#Requires -Version 7.0
$ErrorActionPreference='Stop'
. "$PSScriptRoot/../tools/SlotPolicy.ps1"
$root = Join-Path (Split-Path $PSScriptRoot) ('.local/slot-tests/'+[guid]::NewGuid().ToString('N'))
$db = @{}
foreach ($n in 501..507) {
    $dir = New-Item -ItemType Directory -Path "$root/SLOT$n" -Force
    $file = Join-Path $dir.FullName 'SAVE.DAT'
    "fixture $n" | Set-Content -LiteralPath $file
    [IO.File]::SetLastWriteTimeUtc($file,[datetime]::UtcNow.AddMinutes($n-510))
    if ($n -eq 501) { continue }
    $db["$n"] = @{
        Hash=(Get-FileHash $file).Hash
        Stamp=(Get-Item $file).LastWriteTimeUtc.Ticks
        Type=$(if ($n -lt 505) { 2 } else { 3 })
        Run=$(if ($n -eq 502) { 8 } else { 7 })
    }
}
$plan = Get-RefitSlots $root $db 7 2 3
if ($plan[2] -ne 503 -or $plan[3] -ne 505) { throw 'Incorrect ownership or oldest slot selection' }
'manual' | Set-Content "$root/SLOT503/SAVE.DAT"
[IO.File]::SetLastWriteTimeUtc("$root/SLOT503/SAVE.DAT",[datetime]::new($db['503'].Stamp,[DateTimeKind]::Utc))
$plan = Get-RefitSlots $root $db 7 2 3
if ($plan[2] -ne 508 -or $plan[3] -ne 505) { throw 'Manual override not protected' }
$plan = Get-RefitSlots $root $db 12 15 30
if ($plan[2] -ne 508 -or $plan[3] -ne 509) { throw 'New campaign must have separate slots' }
Write-Host 'PASS: manual, legacy, other campaign, independent limits, oldest, changed contents, separate empty slots'
$gv = Join-Path $root 'globals.bin'
$writer = [IO.BinaryWriter]::new([IO.File]::Create($gv))
try {
    $writer.Write([int]2)
    foreach ($pair in @(@('RftLvl02',22),@('RftRun02',105))) {
        $writer.Write([Text.Encoding]::ASCII.GetBytes($pair[0]))
        $writer.Write([int]$pair[1])
        $writer.Write([int]0)
    }
} finally { $writer.Dispose() }
$read = Read-RefitGlobals $gv
if ($read.Level -ne 22 -or $read.Run -ne 105) { throw 'sfall globals' }
[IO.File]::WriteAllBytes($gv,[byte[]](2,0,0,0))
if ((Read-RefitGlobals $gv).Run) { throw 'Invalid globals' }
$entries = @(@{Run=0;Slot=1;Stamp=400},@{Run=105;Slot=2;Stamp=55},@{Run=105;Slot=527;Stamp=64},@{Run=5;Slot=509;Stamp=120})
$pos = Get-RefitResumePosition $entries 105
if ($pos.ListNum -ne 6 -or $pos.PageOffset -ne 520) { throw 'Newest save in current campaign' }
if ((Get-RefitResumePosition $entries 6) -or (Get-RefitResumePosition $entries 0)) { throw 'No fallback to another campaign' }
Write-Host 'PASS: sfall globals, truncated data, latest save by campaign, no cross-campaign fallback'
