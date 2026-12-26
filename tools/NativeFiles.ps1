#Requires -Version 7.0
# Shared by the builder, the copy-only installer and offline checks.
function Get-RefitBuildStamp([string]$Project) {
    $tree = [Collections.Generic.List[string]]::new()
    $sources = @('tools/Build-Engine.ps1','tools/NativeFiles.ps1','tools/Get-EngineSdk.ps1')
    $sources += Get-ChildItem "$Project/engine" -File | Where-Object Extension -In '.cpp','.h','.inc' |
        Sort-Object Name | ForEach-Object { 'engine/' + $_.Name }
    foreach ($source in $sources) {
        $tree.Add($source + ' ' + (Get-FileHash -LiteralPath "$Project/$source" -Algorithm SHA256).Hash)
    }
    $bytes = [Text.Encoding]::UTF8.GetBytes(($tree -join [Environment]::NewLine))
    $reader = [IO.MemoryStream]::new($bytes)
    try { return (Get-FileHash -InputStream $reader -Algorithm SHA256).Hash }
    finally { $reader.Dispose() }
}

function Test-RefitFiles([string]$Project) {
    $output = "$Project/build/native"
    $spec = Get-Content -Raw -LiteralPath "$output/build.json" | ConvertFrom-Json
    $names = @(Get-ChildItem -LiteralPath $output -Force | ForEach-Object Name)
    if ((Compare-Object $names @('ddraw.dll','Refit.ini','build.json')) -or
        $spec.format -ne 1 -or $spec.sfall -ne '4.5.2') { throw 'Unexpected files in private build/native' }
    if ((Get-FileHash -LiteralPath "$output/ddraw.dll").Hash -ne $spec.library -or
        (Get-FileHash -LiteralPath "$output/Refit.ini").Hash -ne $spec.settings) { throw 'Package checksum mismatch' }
    if ((Get-RefitBuildStamp $Project) -ne $spec.sources) { throw 'Native sources changed. Run tools/Build.ps1 again.' }
    if ((Get-Item "$output/ddraw.dll").VersionInfo.FileVersion -ne '4.5.2') { throw 'Expected sfall 4.5.2' }
    return $spec
}

function Test-RefitGameVersion([string]$Folder) {
    $game = Join-Path $Folder 'fallout2.exe'
    if ((Get-FileHash -LiteralPath $game).Hash -ne '048684F802B05859E2B160FA358BE1B99075BF31B49A312A536645581AA16B5F') {
        throw 'Unrecognized fallout2.exe. This build requires the supported Fallout 2 1.02d executable.'
    }
    if ((Get-Item -LiteralPath "$Folder/ddraw.dll").VersionInfo.FileVersion -ne '4.5.2') { throw 'Tested with sfall 4.5.2 only' }
}

function Get-RefitProfile([string]$Project,[ValidateSet('play','native')][string]$Name) {
    $folder = [IO.Path]::GetFullPath("$Project/.local/$Name")
    $game = Join-Path $folder 'fallout2.exe'
    if (!(Test-Path -LiteralPath $game -PathType Leaf)) { throw 'Missing test copy. Use tools/New-TestGame.ps1 first.' }
    foreach ($part in @("$Project/.local",$folder,"$folder/mods","$folder/data")) {
        if ((Get-Item -LiteralPath $part -Force).Attributes -band [IO.FileAttributes]::ReparsePoint) {
            throw "The test copy must use real folders, got a link: $part"
        }
    }
    Test-RefitGameVersion $folder
    $saveRoot=Join-Path $folder 'DATA/SAVEGAME'
    foreach ($part in @((Get-Item -LiteralPath $saveRoot -Force)) + @(Get-ChildItem -LiteralPath $saveRoot -Force -Directory -Filter 'SLOT*')) {
        if (!$part.PSIsContainer -or ($part.Attributes -band [IO.FileAttributes]::ReparsePoint)) {
            throw "Linked save directory in the private profile: $part"
        }
    }
    $gameIni=[IO.File]::ReadAllText("$folder/fallout2.cfg",[Text.Encoding]::Latin1)
    foreach ($key in @('master_patches','critter_patches')) {
        if ($gameIni -notmatch ('(?im)^'+$key+'=data\s*$')) { throw "Unsafe path $key in private profile" }
    }
    return $folder
}

function Set-RefitIniText([string]$Text,[string]$Section,[string]$Key,[string]$Value,[switch]$OnlyMissing) {
    $line = '(?im)^([ \t]*'+[regex]::Escape($Key)+'[ \t]*=[ \t]*)[^;\r\n]*'
    $block = '(?im)^[ \t]*\['+[regex]::Escape($Section)+'\][^\r\n]*(?:\r?\n|\Z)(?:(?!^[ \t]*\[)[\s\S])*'
    $found = [regex]::Match($Text,$block)
    if (!$found.Success) { return $Text.TrimEnd()+[Environment]::NewLine+"[$Section]"+[Environment]::NewLine+"$Key=$Value"+[Environment]::NewLine }
    $body = $found.Value
    if ($body -match $line) {
        if ($OnlyMissing) { return $Text }
        $body = [regex]::Replace($body,$line,{param($match) $match.Groups[1].Value+$Value})
    } else {
        $body = $body.TrimEnd()+[Environment]::NewLine+"$Key=$Value"+[Environment]::NewLine
    }
    return $Text.Substring(0,$found.Index)+$body+$Text.Substring($found.Index+$found.Length)
}
function Get-RefitModList([string]$Original) {
    # Both optional folders stay intact. sfall consults this file even if it is empty.
    $Original -replace '(?im)^[ \t]*(?:InventoryFilter|Refit)\.dat[ \t]*(?:[;#][^\r\n]*)?\r?(?:\n|\z)',''
}
