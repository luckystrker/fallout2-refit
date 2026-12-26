#Requires -Version 7.0
# This is a local-only review index. Never package it with the game or source.
[CmdletBinding()]
param([Parameter(Mandatory)][hashtable]$Frames)
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot
$out=Join-Path $root '.local/visual'
$items=[Collections.Generic.List[object]]::new()
$seen=@{}
$section=@()
foreach ($row in Get-Content -LiteralPath "$PSScriptRoot/Gallery.txt" -Encoding UTF8) {
    if (!$row.Trim()) {continue}
    $id,$ru,$en=$row.Split('|')
    if (!$ru -or !$en) { throw "Unpaired caption in $row" }
    if ($id -eq '+') { $section=@($ru,$en); continue }
    if ($id -eq 'town' -and !$Frames.ContainsKey('town') -and !$Frames.ContainsKey('en-town')) {continue}
    if ($id -cnotmatch '^[a-z0-9-]+$' -or $seen[$id] -or !$section.Count) {throw "Bad preview key $id"}
    $seen[$id]=$true
    $alt=if ($id -eq 'emblems') { $id } else { "en-$id" }
    foreach ($name in $id,$alt) {
        if (!$Frames.ContainsKey($name) -or !(Test-Path -LiteralPath "$out/$name.png" -PathType Leaf)) {
            throw "Missing preview for $name"
        }
    }
    if ($Frames[$id][0] -ne $Frames[$alt][0] -or $Frames[$id][1] -ne $Frames[$alt][1]) {
        throw "The language switch changed the panel size for $id"
    }
    $items.Add(@{
        key=$id; label=@($ru,$en); section=$section; file=@("$id.png","$alt.png"); size=$Frames[$id]
    })
}
if (!$items.Count) { throw 'Expected local screenshots' }
$json=ConvertTo-Json -InputObject $items.ToArray() -Depth 4 -Compress -EscapeHandling EscapeHtml
$template=[IO.File]::ReadAllText("$PSScriptRoot/Review.html")
$marker='/*LOCAL_FRAMES*/[]'
if (!$template.Contains($marker)) {throw 'Missing gallery slot'}
$page=$template.Replace($marker,$json)
[IO.File]::WriteAllText("$out/index.html",$page,[Text.UTF8Encoding]::new($false))
Write-Host "Review          $($items.Count) bilingual views in .local/visual/index.html"
