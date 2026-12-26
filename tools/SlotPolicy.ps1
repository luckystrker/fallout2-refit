# Only a completed save from this run and category may be recycled.
function Test-RefitSlot($Root,$Catalogue,[int]$Number,[int]$Run,[int]$Type) {
    $entry = $Catalogue["$Number"]
    if (!$entry -or $entry.Run -ne $Run -or $entry.Type -ne $Type -or $Number -lt 501 -or $Number -gt 990) { return $false }
    $slot = Get-Item -LiteralPath "$Root/SLOT$Number" -ErrorAction SilentlyContinue
    if (!$slot -or $slot.LinkType) { return $false }
    $file = Get-Item -LiteralPath "$Root/SLOT$Number/SAVE.DAT" -ErrorAction SilentlyContinue
    if (!$file -or $file.LinkType -or $file.LastWriteTimeUtc.Ticks -ne $entry.Stamp) { return $false }
    return (Get-FileHash -LiteralPath $file.FullName).Hash -eq $entry.Hash
}
function Get-RefitSlots($Root,$Catalogue,[int]$Run,[int]$QuickLimit,[int]$AutoLimit) {
    $next = @{}
    $candidate = 501
    foreach ($kind in 2,3) {
        $limit = if ($kind -eq 2) { $QuickLimit } else { $AutoLimit }
        $pool = @($Catalogue.Keys | Where-Object {
            Test-RefitSlot $Root $Catalogue ([int]$_) $Run $kind
        } | Sort-Object { $Catalogue[$_].Stamp })
        if ($pool.Count -ge $limit) {
            $next[$kind] = [int]$pool[0]
        } else {
            while ($candidate -le 990 -and (Test-Path -LiteralPath "$Root/SLOT$candidate")) { $candidate++ }
            $next[$kind] = if ($candidate -le 990) { $candidate } else { 0 }
            $candidate++
        }
    }
    return $next
}

# sfall 4.5.2 stores eight-byte names followed by a value and a reserved word.
# Ignore unsupported, incomplete or older records. Never write into a slot.
function Read-RefitGlobals([string]$Path) {
    $empty = @{Run=0;Level=0}
    if (!(Test-Path -LiteralPath $Path -PathType Leaf)) { return $empty }
    $reader = [IO.BinaryReader]::new([IO.File]::OpenRead($Path))
    try {
        if ($reader.BaseStream.Length -lt 4) { return $empty }
        $count = $reader.ReadUInt32()
        if ($count -gt 65536 -or 4L + 16L * $count -gt $reader.BaseStream.Length) { return $empty }
        $result = $empty.Clone()
        for ($i=0; $i -lt $count; $i++) {
            $key = [Text.Encoding]::ASCII.GetString($reader.ReadBytes(8))
            $value = $reader.ReadInt32()
            $null = $reader.ReadInt32()
            if ($key -ceq 'RftRun02' -and $value -gt 0) { $result.Run = $value }
            if ($key -ceq 'RftLvl02' -and $value -in (1..99)) { $result.Level = $value }
        }
        return $result
    } finally { $reader.Dispose() }
}

function Get-RefitResumePosition($Entries, [int]$Run) {
    if ($Run -le 0) { return }
    $latest = $Entries | Where-Object { $_.Run -eq $Run -and $_.Slot -ge 1 -and $_.Slot -le 1000 } |
        Sort-Object Stamp -Descending | Select-Object -First 1
    if (!$latest) { return }
    $row = ($latest.Slot - 1) % 10
    return @{ListNum=$row;PageOffset=($latest.Slot - 1 - $row)}
}
