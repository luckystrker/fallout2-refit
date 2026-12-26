#Requires -Version 7.0
[CmdletBinding()]
param([ValidateSet('play','native')][string]$Profile='play',[switch]$CheckOnly)
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot
. "$PSScriptRoot/NativeFiles.ps1"
$spec=Test-RefitFiles $root
$package="$root/build/native"
$base=Get-RefitProfile $root $Profile
if (Get-Process -Name fallout2 -ErrorAction SilentlyContinue | Where-Object Path -eq "$base\fallout2.exe") {
    throw 'This copy of the game is running. No changes made.'
}
$encoding=[Text.Encoding]::Latin1
function Read-RefitConfig([string]$Name) {
    $path="$base/$Name"
    if (!(Test-Path -LiteralPath $path)) { return '' }
    return [IO.File]::ReadAllText($path,$encoding)
}
$updates=[ordered]@{}
$order=Read-RefitConfig 'mods/mods_order.txt'
if (!(Test-Path -LiteralPath "$base/mods/mods_order.txt")) {
    $order = ((Get-ChildItem "$base/mods" -Filter '*.dat' | Sort-Object Name).Name -join [Environment]::NewLine)
}
$updates['mods/mods_order.txt']=Get-RefitModList $order
$mods=Read-RefitConfig 'mods/sfall-mods.ini'
# The first install enables full control. Respect later changes in the player's menu.
if (!(Test-Path "$base/RefitPrefs.ini")) {
    $mods=Set-RefitIniText $mods CombatControl Mode 2
}
$mods=Set-RefitIniText $mods Highlighting Key 0
$updates['mods/sfall-mods.ini']=$mods
$engine=Read-RefitConfig 'ddraw.ini'
$engine=Set-RefitIniText $engine Input ToggleItemHighlightsKey 0
$engine=Set-RefitIniText $engine Misc ExtraSaveSlots 1
$updates['ddraw.ini']=$engine
# Let the map fill the area behind the native 100 px strip. With the
# dashboard hidden (H) the entire window remains available to the player.
$hrp=Read-RefitConfig 'f2_res.ini'
if (!$hrp) { throw 'This profile needs the high-resolution patch configuration.' }
$updates['f2_res.ini']=Set-RefitIniText $hrp IFACE IFACE_BAR_MODE 1
$profileText=Read-RefitConfig 'Refit.ini'
if (!$profileText) { $profileText=[IO.File]::ReadAllText("$package/Refit.ini",$encoding) }
$profileText=Set-RefitIniText $profileText Profile Native 1
$profileText=Set-RefitIniText $profileText Profile FitWindow 1 -OnlyMissing
$profileText=Set-RefitIniText $profileText Diagnostics ScreenLog 0 -OnlyMissing
$profileText=Set-RefitIniText $profileText Extras GrowthPreview 0 -OnlyMissing
$updates['Refit.ini']=$profileText
$changed=[Collections.Generic.List[string]]::new()
foreach ($file in @($updates.Keys)+@('ddraw.dll')) {
    $target="$base/$file"
    if (Test-Path -LiteralPath $target) {
        $attr=(Get-Item -LiteralPath $target -Force).Attributes
        if ($attr -band ([IO.FileAttributes]::ReadOnly -bor [IO.FileAttributes]::ReparsePoint -bor [IO.FileAttributes]::Directory)) {
            throw "Expected regular writable file: $file"
        }
        if ($file -eq 'ddraw.dll') {
            if ((Get-FileHash -LiteralPath $target).Hash -eq $spec.library) { continue }
        } elseif ((Read-RefitConfig $file) -ceq $updates[$file]) { continue }
    }
    $changed.Add($file)
}
if ($CheckOnly) { return $changed.ToArray() }
if (!$changed.Count) { Write-Host "Refit is current in .local/$Profile";return }
# Prepare all bytes before replacing files. Configuration is Latin-1 here to
# preserve every untouched CP1251 byte. No save slot is opened by this script.
$transaction=Join-Path $root ('.local/install/'+$Profile+'-'+(Get-Date -Format 'yyyyMMdd-HHmmss-fff'))
foreach ($file in $changed) {
    $null=[IO.Directory]::CreateDirectory((Split-Path "$transaction/before/$file"))
    $null=[IO.Directory]::CreateDirectory((Split-Path "$transaction/after/$file"))
    if (Test-Path -LiteralPath "$base/$file") { Copy-Item -LiteralPath "$base/$file" -Destination "$transaction/before/$file" }
    if ($file -eq 'ddraw.dll') {
        Copy-Item -LiteralPath "$package/ddraw.dll" -Destination "$transaction/after/$file"
    } else {
        [IO.File]::WriteAllText("$transaction/after/$file",$updates[$file],$encoding)
    }
}
$applied=[Collections.Generic.List[string]]::new()
try {
    foreach ($file in $changed) {
        $applied.Add($file)
        [IO.File]::Copy("$transaction/after/$file","$base/$file",$true)
        if ((Get-FileHash -LiteralPath "$base/$file").Hash -ne (Get-FileHash -LiteralPath "$transaction/after/$file").Hash) {
            throw "Write verification failed for $file"
        }
    }
} catch {
    $failure=$_
    foreach ($file in $applied) {
        if (Test-Path -LiteralPath "$transaction/before/$file") {
            [IO.File]::Copy("$transaction/before/$file","$base/$file",$true)
        } elseif (Test-Path -LiteralPath "$base/$file") {
            Move-Item -LiteralPath "$base/$file" -Destination "$transaction/$([IO.Path]::GetFileName($file)).incomplete"
        }
    }
    throw $failure
}
Copy-Item -LiteralPath "$package/build.json" -Destination "$transaction/build.json"
Write-Host "Installed in .local/$Profile. Previous files are in $transaction/before"
