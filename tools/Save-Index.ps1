#Requires -Version 7.0
[CmdletBinding()]
param([ValidateSet('game','integration','native','play')][string]$Profile = 'play', [switch]$Resume)
$ErrorActionPreference='Stop'
$base = Join-Path (Split-Path $PSScriptRoot) ".local/$Profile"
$encoding = [Text.Encoding]::GetEncoding(1251)
function Read-Field([byte[]]$Buffer, [int]$Offset, [int]$Width) {
    ($encoding.GetString($Buffer,$Offset,$Width).Split([char]0)[0] -replace '[\x00-\x1F\[\]]',' ').Trim()
}
$root = "$base/DATA/SAVEGAME"
$slots = @(Get-ChildItem -LiteralPath $root -Directory | Where-Object Name -Match '^SLOT\d{2,4}$' |
    ForEach-Object { Get-Item -LiteralPath "$($_.FullName)/SAVE.DAT" -ErrorAction SilentlyContinue } |
    Sort-Object LastWriteTimeUtc -Descending)
function Export-SlotPreview([byte[]]$Data,[int]$Number) {
    # SAVE.DAT starts with a 131-byte header and a 224x133 indexed thumbnail.
    if ($Data.Length -lt 29923 -or !$palette) { return 0 }
    $dir = Join-Path $base 'DATA/Refit'
    [IO.Directory]::CreateDirectory($dir) | Out-Null
    $file = Join-Path $dir "$Number.pcx"
    $image = [IO.MemoryStream]::new()
    try {
        $header = [byte[]]::new(128)
        $header[0]=10
        $header[1]=5
        $header[2]=1
        $header[3]=8
        $header[8]=223
        $header[10]=132
        $header[12]=224
        $header[14]=133
        $header[65]=1
        $header[66]=224
        $header[68]=1
        $image.Write($header,0,128)
        for ($p=131; $p -lt 29923; $p++) {
            if ($Data[$p] -ge 192) { $image.WriteByte(193) }
            $image.WriteByte($Data[$p])
        }
        $image.WriteByte(12)
        $image.Write($palette,0,768)
        [IO.File]::WriteAllBytes($file,$image.ToArray())
        return 1
    } finally { $image.Dispose() }
}
$palette = $null
if (Test-Path "$base/DATA/color.pal") {
    $palette = [IO.File]::ReadAllBytes("$base/DATA/color.pal")
    for ($p=0; $p -lt 768; $p++) { $palette[$p] = [Math]::Min(255,4*$palette[$p]) }
}
$managed = @{}
if (Test-Path "$base/RefitManaged.json") {
    $managed = Get-Content -LiteralPath "$base/RefitManaged.json" -Raw | ConvertFrom-Json -AsHashtable
}
. "$PSScriptRoot/SlotPolicy.ps1"
$entries = [Collections.Generic.List[object]]::new()
$index = 0
$lines = foreach ($slot in $slots) {
    $buffer = [byte[]]::new(29923)
    $stream = $slot.OpenRead()
    try { if ($stream.Read($buffer,0,29923) -lt 29923) { continue } } finally { $stream.Dispose() }
    if ((Read-Field $buffer 0 24) -ne 'FALLOUT SAVE FILE') { continue }
    $num = [int]$slot.Directory.Name.Substring(4)
    $name = Read-Field $buffer 29 32
    $comment = Read-Field $buffer 61 30
    $map = Read-Field $buffer 115 16
    $type = 4
    if (Test-Path -LiteralPath "$base/RefitStart.txt") {
        if ($slot.LastWriteTimeUtc.Ticks -gt [long](Get-Content "$base/RefitStart.txt" -First 1)) {
            $type = if ($comment -like 'QUICK:*') { 2 } elseif ($comment -like 'AUTO:*') { 3 } else { 1 }
        }
    }
    $meta = Read-RefitGlobals (Join-Path $slot.Directory.FullName 'sfallgv.sav')
    $group = $meta.Run
    $entry = $managed["$num"]
    if ($entry -and $entry.Hash -eq (Get-FileHash $slot.FullName).Hash) {
        $group = $entry.Run
        $type = $entry.Type
    }
    $entries.Add(@{Slot=$num;Run=$group;Stamp=$slot.LastWriteTimeUtc.Ticks})
    "[S$index]"
    "Level=$($meta.Level)"
    "Preview=$(Export-SlotPreview $buffer $num)"
    "Run=$group"
    "GameDate=$([int]$buffer[104]).$([int]$buffer[102]).$([int]$buffer[105]*256+$buffer[106])"
    "Slot=$num"
    "Type=$type"
    "Hero=$name"
    "Title=$num   $name   $comment"
    "Comment=$comment"
    "Map=$map"
    "Date=$($slot.LastWriteTime.ToString('dd.MM.yyyy HH:mm'))"
    $index++
}
if (!(Test-Path "$base/RefitStart.txt")) { [DateTime]::UtcNow.Ticks | Set-Content "$base/RefitStart.txt" -Encoding ascii }
[IO.File]::WriteAllLines("$base/RefitIndex.ini",[string[]](@('[Index]',"Count=$index",'NextAuto=0')+$lines),$encoding)
Write-Host "$index saves indexed without modifying slots"
if ($Resume -and (Test-Path "$base/RefitActive.ini")) {
    $state = Get-Content -LiteralPath "$base/RefitActive.ini" -Raw
    if ($state -match '(?m)^Run=(\d+)') {
        $position = Get-RefitResumePosition $entries ([int]$Matches[1])
        if ($position) {
            @('[POSITION]',"ListNum=$($position.ListNum)","PageOffset=$($position.PageOffset)") |
                Set-Content -LiteralPath "$root/slotdat.ini" -Encoding ascii
            Write-Host "Load menu selection: $($position.PageOffset + $position.ListNum + 1)"
        }
    }
}
