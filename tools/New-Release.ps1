#Requires -Version 7.3
# Package local release products only. Publishing is a separate, explicit action.
[CmdletBinding()]
param()
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot
. "$PSScriptRoot/NativeFiles.ps1"
$spec = Test-RefitFiles $root
$version = (Get-Content -LiteralPath "$root/VERSION" -Raw).Trim()
if ($version -notmatch '^\d+\.\d+\.\d+$') { throw 'Expected a numeric version.' }
if (git -C $root status --porcelain) { throw 'Commit the intended sources before making a release.' }
$sha = git -C $root rev-parse --verify HEAD
if ($LASTEXITCODE -ne 0) { throw 'No source revision.' }
$up = "$root/.local/sfall"
$revision = git -C $up rev-parse --verify HEAD
if ($revision -ne '82f6b04e3b9f3bbaa177fc66b1231dd8f7c25377') { throw 'sfall revision mismatch' }
$dir = "$root/build/release"
$setup = "$dir/Fallout2-Refit-Setup.exe"
$names = @('Fallout2-Refit-Setup.exe')
$products = $names + @('Fallout2-Refit-Source.zip','SHA256SUMS.txt')
foreach ($item in Get-ChildItem -LiteralPath $dir -Force) {
    if ($item.PSIsContainer -or $item.Name -cnotin $products -or $item.Attributes -band [IO.FileAttributes]::ReparsePoint) {
        throw "Unexpected file in release folder: $($item.Name)"
    }
}
foreach ($name in $names) {
    $file = Get-Item -LiteralPath "$dir/$name"
    if (!$file.Length -or $file.Attributes -band [IO.FileAttributes]::ReparsePoint) { throw "Unexpected $name" }
}
if ((Get-Item -LiteralPath $setup).VersionInfo.ProductVersion -ne $version) { throw 'Setup version mismatch' }
# Check exact embedded resource bytes without running the installer.
$assembly = [Reflection.Assembly]::Load([IO.File]::ReadAllBytes($setup))
foreach ($pair in @{
        engine='build/native/ddraw.dll'; settings='build/native/Refit.ini'; license='LICENSE'
        wasteland='installer/art/wasteland.jpg'; wordmark='installer/art/wordmark.png'
    }.GetEnumerator()) {
    $stream = $assembly.GetManifestResourceStream($pair.Key)
    if (!$stream) { throw "Missing installer resource $($pair.Key)" }
    try {
        $hash = (Get-FileHash -InputStream $stream).Hash
        if ($hash -ne (Get-FileHash -LiteralPath "$root/$($pair.Value)").Hash) { throw "Stale resource $($pair.Key)" }
    } finally { $stream.Dispose() }
}
if ($assembly.GetType('Refit.SetupChecks')) { throw 'This is a test build' }
$engine = "$root/.local/engine"
if ((Get-FileHash -LiteralPath "$engine/Release/ddraw.dll").Hash -ne $spec.library) { throw 'Engine differs from setup' }
$native = @(Get-ChildItem -LiteralPath "$root/engine" -File | Where-Object Extension -In '.cpp','.inc','.h')
foreach ($unit in $native) {
    if ((Get-FileHash -LiteralPath "$engine/$($unit.Name)").Hash -ne (Get-FileHash -LiteralPath $unit.FullName).Hash) {
        throw "The integrated source differs from engine/$($unit.Name)"
    }
}

# The archive has exactly the committed tree plus the actual source tree
# compiled by Build-Engine. The upstream tools directory contains an unused
# binary. Select by tracked filename and extension, never archive .local.
$units = @(git -C $up ls-tree -r --name-only $revision -- sfall | Where-Object {
    $_ -match '^sfall/.+\.(?:h|cpp|inc|hlsl|rc|sln|vcxproj|filters|def|ini|editorconfig|xml|md|cmd|template)$'
} | ForEach-Object { $_.Substring(6) })
$units += $native.Name
if ($units.Count -lt 350 -or $units -notcontains 'ddraw.vcxproj' -or $units -notcontains 'Refit.cpp') { throw 'Incomplete source tree' }
$archiveName = 'Fallout2-Refit-Source.zip'
$archive = "$dir/$archiveName"
$stage = Join-Path "$root/build" ('package-' + [guid]::NewGuid().ToString('N') + '.zip')
git -C $root archive --format=zip "--output=$stage" $sha
if ($LASTEXITCODE) { throw 'Could not archive source revision' }
$zip = [IO.Compression.ZipFile]::Open($stage,[IO.Compression.ZipArchiveMode]::Update)
try {
    $stamp = $zip.GetEntry('VERSION').LastWriteTime
    foreach ($entry in $zip.Entries) {
        if ($entry.FullName -match '(?i)(^|/)(\.local|build|savegame|\.git|data|mods)/|\.(?:exe|dll|sav|dat|int|pdb|log|bak|obj|bmp)$' -or
            ($entry.Name -and $entry.Name -notmatch '^(?:\.gitattributes|\.gitignore|VERSION|LICENSE)$|\.(?:md|txt|svg|jpg|png|ico|ps1|py|cmd|cs|cpp|inc|h|html|manifest|ssl)$')) {
            throw "Private file found in source archive: $($entry.FullName)"
        }
    }
    function Add-RefitSourceEntry([string]$Local,[string]$Name) {
        if ((Get-Item -LiteralPath $Local -Force).Attributes -band [IO.FileAttributes]::ReparsePoint) { throw $Local }
        $entry = [IO.Compression.ZipFileExtensions]::CreateEntryFromFile($zip,$Local,$Name,[IO.Compression.CompressionLevel]::Optimal)
        $entry.LastWriteTime = $stamp
    }
    foreach ($unit in $units | Sort-Object -Unique) {
        if ($unit -match '(^|/)\.\.(/|$)|^/|:') { throw $unit }
        Add-RefitSourceEntry "$engine/$unit" "patched/sfall/$unit"
    }
    Add-RefitSourceEntry "$root/build/native/Refit.ini" 'patched/Refit.ini'
    Add-RefitSourceEntry "$up/LICENSE" 'patched/LICENSE'
    Add-RefitSourceEntry "$up/README.md" 'patched/UPSTREAM.md'
    $entry = $zip.CreateEntry('patched/BUILD.txt')
    $entry.LastWriteTime = $stamp
    $writer = [IO.StreamWriter]::new($entry.Open(),[Text.UTF8Encoding]::new($false))
    try {
        $writer.WriteLine("Fallout 2 Refit $version ($sha)")
        $writer.WriteLine("Modified sfall 4.5.2 source from https://github.com/sfall-team/sfall at $revision")
        $writer.WriteLine('See LICENSE, UPSTREAM.md, ../docs/build.en.md and ../tools/Build-Engine.ps1 for source and integration details.')
        $writer.WriteLine('To build this exact tree with VS 2022, Windows SDK and prepared DXSDK, run from the ZIP root in PowerShell 7.3+')
        $writer.WriteLine('.\tools\Build-FromArchive.ps1 -Sdk D:\SDK\DXSDK_Jun2010')
        $writer.WriteLine("Original release ddraw.dll SHA-256 $($spec.library)")
        $writer.WriteLine("Original release Refit.ini SHA-256 $($spec.settings)")
    } finally { $writer.Dispose() }
} finally { $zip.Dispose() }

$check = [IO.Compression.ZipFile]::OpenRead($stage)
try {
    foreach ($unit in $units) {
        $stream = $check.GetEntry("patched/sfall/$unit").Open()
        try {
            if ((Get-FileHash -InputStream $stream).Hash -ne (Get-FileHash -LiteralPath "$engine/$unit").Hash) {
                throw "Source archive mismatch for $unit"
            }
        } finally { $stream.Dispose() }
    }
    Write-Host "Verified $($units.Count) integrated sfall source files and $($check.Entries.Count) ZIP entries."
} finally { $check.Dispose() }
[IO.File]::Move($stage,$archive,$true)
$names += $archiveName
$lines = foreach ($name in $names) { (Get-FileHash -LiteralPath "$dir/$name").Hash.ToLowerInvariant() + '  ' + $name }
[IO.File]::WriteAllText("$dir/SHA256SUMS.txt", ($lines -join [char]10) + [char]10, [Text.Encoding]::ASCII)
$lines
