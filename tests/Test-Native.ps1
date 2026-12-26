#Requires -Version 7.0
[CmdletBinding()]
param([switch]$TestGame,[ValidateSet('play','native')][string]$Profile='play')
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot
. "$root/tools/NativeFiles.ps1"
foreach ($script in Get-ChildItem "$root/tools","$root/tests" -Filter '*.ps1') {
    $errors=$null
    $null=[Management.Automation.Language.Parser]::ParseFile($script.FullName,[ref]$null,[ref]$errors)
    if ($errors) { throw $errors[0] }
}
$spec=Test-RefitFiles $root
$code=[IO.File]::ReadAllBytes("$root/build/native/ddraw.dll")
$head=[BitConverter]::ToInt32($code,60)
if ([BitConverter]::ToUInt16($code,$head+4) -ne 332 -or !([BitConverter]::ToUInt16($code,$head+22) -band 8192)) {
    throw 'The engine must be a Win32 library'
}
$compiled=[Text.Encoding]::GetEncoding(1251).GetString($code)
foreach ($needle in 'Refit / native init','RefitPrefs.ini','Применить предмет','К ответам','Обмен на $','В отряде $','Traded $','Party cash $','Fast Shot','Стрельба навскидку','Очки навыков','Контейнеры','Ctrl+F','Interface language','Use item','Skill points','Containers','Mark read','Close inventory','InterfaceLanguage') {
    if (!$compiled.Contains($needle)) { throw "Missing compiled resource $needle" }
}
foreach ($needle in 'rftside','rftlist','rfthud','rftcard') {
    if ($compiled.Contains($needle)) { throw "Obsolete script window $needle" }
}
$bridges=@{
    'main.cpp'=@('refit::install()')
    'WinProc.cpp'=@('refit::windowActivation','refit::titleInput','RefitMenuHook()')
    'Modules/BugFixes.cpp'=@('refit::barterInput')
    'Modules/Interface.cpp'=@('refit::screenCursor','call RefitWindowAtMouse;')
    'HRP/ViewMap/EdgeClipping.cpp'=@('refit::mapClip')
    'InputFuncs.cpp'=@('refit::wheel','refit::key','refit::captureMouse')
    'Modules/HeroAppearance.cpp'=@('refit::editorInput()')
    'Modules/Perks.cpp'=@('RefitPerkInfo','RefitAwards')
    'Modules/Stats.cpp'=@('RefitXP')
    'Modules/LoadGameHook.cpp'=@('refit::showFieldGuide','refit::skillResult','refit::vaultLoad','refit::vaultSave','refit::saveComplete','refit::saveFailure','refit::beforeTravel')
    'Modules/ExtraSaveSlots.cpp'=@('refit::nativeSlots','refit::customTitle')
    'Modules/MainLoopHook.cpp'=@('refit::fieldInput')
    'Modules/Worldmap.cpp'=@('refit::worldInput','RefitTravelTime')
    'Modules/QuestList.cpp'=@('RefitQuestFailed')
    'Modules/HookScripts/MiscHs.cpp'=@('RefitPrice','refit::pricingForHero()','HookScripts::InjectingHook(HOOK_BARTERPRICE)')
    'Game/GUI/render.cpp'=@('refit::fieldPixels')
    'Modules/SpeedPatch.cpp'=@('RefitSpeed')
}
$connections=0
foreach ($unit in $bridges.Keys) {
    $body=[IO.File]::ReadAllText("$root/.local/engine/$unit",[Text.Encoding]::Latin1)
    foreach ($call in $bridges[$unit]) {
        if (!$body.Contains($call)) { throw "Missing engine connection $unit $call" }
        $connections++
    }
}
foreach ($source in Get-ChildItem "$root/engine" -File | Where-Object Extension -In '.cpp','.h','.inc') {
    $staged="$root/.local/engine/$($source.Name)"
    if (!([IO.File]::ReadAllText($source.FullName) -ceq [IO.File]::ReadAllText($staged))) {
        throw "Engine source not synchronized: $($source.Name)"
    }
}
# Check install rules without touching a real INI.
$old="[Other]`nKey=42`n[Highlighting]`nKey=42`n[CombatControl]`nMode=2`n"
$adjusted=Set-RefitIniText $old Highlighting Key 0
if ($adjusted -cne $old.Replace("[Highlighting]`nKey=42","[Highlighting]`nKey=0")) { throw 'INI edit escaped its section' }
if ((Set-RefitIniText $adjusted CombatControl Mode 3 -OnlyMissing) -cne $adjusted) { throw 'Custom setting was reset' }
if ((Get-RefitModList "Example.dat`r`nRefit.dat`r`nOther.DAT`r`ninventoryfilter.DAT`r`n") -cne "Example.dat`r`nOther.DAT`r`n") { throw 'Load order preservation' }
Write-Host "PASS  Private Win32 package, matching code, $connections sfall connections, install rules"
if (!$TestGame) { return }
$base=Get-RefitProfile $root $Profile
if ((Get-FileHash -LiteralPath "$base/ddraw.dll").Hash -ne $spec.library) { throw 'Installed native module differs' }
$mods=[IO.File]::ReadAllText("$base/mods/mods_order.txt",[Text.Encoding]::Latin1)
if ((Get-RefitModList $mods) -cne $mods -or (Test-Path "$base/DATA/scripts/gl_refit.int")) { throw 'Conflicting script interface is active' }
$local=[IO.File]::ReadAllText("$base/Refit.ini")
if ($local -notmatch '(?ims)^\[Profile\][^\[]*?^Native=1\b') { throw 'Native interface disabled' }
$sfall=[IO.File]::ReadAllText("$base/mods/sfall-mods.ini",[Text.Encoding]::Latin1)
if ($sfall -notmatch '(?ims)^\[Highlighting\][^\[]*?^Key=0\b') { throw 'Duplicate highlighting key' }
if (!(Test-Path "$base/RefitPrefs.ini") -and $sfall -notmatch '(?ims)^\[CombatControl\][^\[]*?^Mode=2\b') { throw 'Expected full party control on first install' }
$engine=[IO.File]::ReadAllText("$base/ddraw.ini",[Text.Encoding]::Latin1)
if ($engine -notmatch '(?im)^ExtraSaveSlots=1\b' -or $engine -notmatch '(?im)^ToggleItemHighlightsKey=0\b') { throw 'Check sfall compatibility options' }
$hrp=[IO.File]::ReadAllText("$base/f2_res.ini",[Text.Encoding]::Latin1)
if ($hrp -notmatch '(?ims)^\[IFACE\][^\[]*?^\s*IFACE_BAR_MODE\s*=\s*1\b') { throw 'Expected map behind the dashboard' }
$pending=@(& "$root/tools/Install-Native.ps1" -Profile $Profile -CheckOnly)
if ($pending.Count) { throw "Install was not stable: $pending" }
# Read the game as a file. Never create a process or load the DLL in this suite.
$exe=[IO.File]::ReadAllBytes("$base/fallout2.exe")
$section=[BitConverter]::ToInt32($exe,60)
$imageBase=[BitConverter]::ToInt32($exe,$section+52)
$count=[BitConverter]::ToUInt16($exe,$section+6)
$first=$section+24+[BitConverter]::ToUInt16($exe,$section+20)
function Get-RefitSectionPosition([int]$Address) {
    for ($i=0;$i -lt $count;++$i) {
        $row=$first+$i*40
        $relative=$Address-$imageBase-[BitConverter]::ToInt32($exe,$row+12)
        if ($relative -ge 0 -and $relative+5 -le [BitConverter]::ToInt32($exe,$row+16)) {
            return $relative+[BitConverter]::ToInt32($exe,$row+20)
        }
    }
    throw "Address not in game $Address"
}
$bindings=[IO.File]::ReadAllText("$root/.local/sfall/sfall/FalloutEngine/FunctionOffsets_def.h",[Text.Encoding]::Latin1)
$names=@{}
foreach ($entry in [regex]::Matches($bindings,'FUNC\(\s*(\w+),\s*0x([\da-fA-F]+)')) {
    $names[$entry.Groups[1].Value]=[Convert]::ToInt32($entry.Groups[2].Value,16)
}
if ($names['skill_points_'] -ne 0x4AA680 -or
    (Get-Content "$root/engine/EngineCalls.inc" -Raw) -notmatch 'WRAP_WATCOM_FUNC2\(long, skill_points, fo::GameObject\*, critter, long, skill\)') {
    throw 'Expected the two-argument invested-points function for skill breakdowns'
}
$checks=@{}
foreach ($file in Get-ChildItem "$root/engine" -Filter '*.h') {
    $doc=Get-Content $file.FullName -Raw
    foreach ($entry in [regex]::Matches($doc,'atCall\(\s*0x([\da-fA-F]+)\s*,\s*fo::funcoffs::(\w+)\)')) {
        $checks[[Convert]::ToInt32($entry.Groups[1].Value,16)]=$entry.Groups[2].Value
    }
    foreach ($name in @('positions','edgeSites')) {
        $set=[regex]::Match($doc,'initializer_list<DWORD>\s+'+$name+'=\{(.+?)\}')
        if (!$set.Success) { continue }
        $fn=if ($name -eq 'positions') { 'mouse_get_position_' } else { 'gmouse_check_scrolling_' }
        foreach ($number in [regex]::Matches($set.Groups[1].Value,'0x([\da-fA-F]+)')) {
            $checks[[Convert]::ToInt32($number.Groups[1].Value,16)]=$fn
        }
    }
}
# World zoom must also cover the two independent reads used to act on a
# click. A matching hover hex alone does not prove movement or object use.
foreach ($site in 0x418014,0x44B6C5,0x44CEE1) {
    if ($checks[$site] -ne 'mouse_get_position_') { throw ('Missing world mouse conversion at 0x{0:X}' -f $site) }
}
if ($checks.Count -lt 20) { throw "Incomplete game address coverage: $($checks.Count)" }
foreach ($id in $checks.Keys) {
    $index=Get-RefitSectionPosition $id
    $target=$id+5+[BitConverter]::ToInt32($exe,$index+1)
    if ($exe[$index] -ne 232 -or $target -ne $names[$checks[$id]]) { throw ('Unexpected 0x{0:X} {1}' -f $id,$checks[$id]) }
}
$roofMask=[BitConverter]::ToString($exe,(Get-RefitSectionPosition 0x44CF04),5)
if ($roofMask -ne 'A1-AC-10-66-00' -or $names['square_num_roof_'] -ne 0x4B1F4C -or
    $names['square_roof_intersect_'] -ne 0x4B2B10 -or $names['obj_intersects_with_'] -ne 0x48C340) {
    throw 'Roof and cursor layout changed'
}
$mapCoords=[BitConverter]::ToString($exe,(Get-RefitSectionPosition 0x4BFE89),14)
if ($mapCoords -ne '01-EF-8B-6C-24-04-01-C5-83-EF-16-83-ED-15') { throw 'World map coordinate layout changed' }
$endTurn=[BitConverter]::ToString($exe,(Get-RefitSectionPosition 0x422870),9)
if ($endTurn -ne '83-3D-9C-D3-56-00-00-7E-2F') { throw 'Combat turn check failed' }
$quests=@(Get-Content "$base/DATA/DATA/quests.txt" -Encoding 1251 | Where-Object { $_ -match '^\s*\d+\s*,' })
$towns=@(Get-Content "$base/DATA/DATA/city.txt" -Encoding 1251 | Where-Object { $_ -match '^\s*world_pos\s*=' })
if (!$quests.Count -or !$towns.Count) { throw 'RP data files missing' }
Write-Host "PASS  Installed copy, $(2+$checks.Count) engine locations, $($quests.Count) quests and $($towns.Count) locations"
