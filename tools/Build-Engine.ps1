#Requires -Version 7.0
[CmdletBinding()]
param([switch]$Install, [ValidateSet('native','play')][string]$Profile='play')
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot
$work = Join-Path $root '.local'
$base = Join-Path $work $Profile
$src = Join-Path $work 'sfall/sfall'
$dest = Join-Path $work 'engine'
$vswhere = Join-Path ([Environment]::GetFolderPath('ProgramFilesX86')) 'Microsoft Visual Studio/Installer/vswhere.exe'
$vs = & $vswhere -latest -version '[17,18)' -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (!$vs) { throw 'Visual Studio 2022 with MSVC for Win32 is required' }
if (!(Test-Path "$src/ddraw.sln") -or !(Test-Path "$work/DXSDK/DXSDK_Jun2010/Lib/x86/dinput.lib")) {
    throw 'Run tools/Get-EngineSdk.ps1 first'
}
if ((git -C "$work/sfall" rev-parse HEAD) -ne '82f6b04e3b9f3bbaa177fc66b1231dd8f7c25377') { throw 'Expected sfall v4.5.2' }
if (!(Test-Path "$dest/ddraw.sln")) {
    $null = [IO.Directory]::CreateDirectory($dest)
    robocopy $src $dest /E /XJ /XD Release Debug ReleaseXP DevXP .vs /XF *.obj *.exe *.pdb *.dll /R:0 /W:0 /NFL /NDL /NP /NJH /NJS
    if ($LASTEXITCODE -ge 8) { throw 'Failed to copy sfall sources.' }
}
# Write only changed sources to preserve incremental builds. Keep the upstream checkout intact.
function Write-RefitSource([string]$Path, [string]$Content, [Text.Encoding]$Encoding) {
    if (!(Test-Path -LiteralPath $Path) -or [IO.File]::ReadAllText($Path,$Encoding) -cne $Content) {
        [IO.File]::WriteAllText($Path,$Content,$Encoding)
    }
}
function Edit-RefitSource([string]$Name,[array]$Changes) {
    $enc = [Text.Encoding]::Latin1
    $source = [IO.File]::ReadAllText("$src/$Name",$enc)
    foreach ($change in $Changes) {
        if (!$source.Contains($change[0])) { throw "Unrecognised $Name source near $($change[0])" }
        $source = $source.Replace($change[0], ($change[1..($change.Count - 1)] -join ''))
    }
    Write-RefitSource "$dest/$Name" $source $enc
}
$nl = [Environment]::NewLine
$entry = '<ClCompile Include="main.cpp" />'
Edit-RefitSource ddraw.vcxproj @(, @($entry, $entry + $nl + '    <ClCompile Include="Refit.cpp"><PrecompiledHeader>NotUsing</PrecompiledHeader><AdditionalOptions>/source-charset:utf-8 /execution-charset:.1251 /std:c++17 %(AdditionalOptions)</AdditionalOptions></ClCompile>'))
Edit-RefitSource main.cpp @(
    @('#include "Modules\Worldmap.h"', '#include "Modules\Worldmap.h"' + $nl + '#include "Bridge.h"'),
    @('manager.initAll();', 'manager.initAll();' + $nl + '    refit::install();')
)
Edit-RefitSource 'Game/GUI/render.cpp' @(
    @('#include "render.h"', '#include "render.h"' + $nl + '#include "../../Bridge.h"'),
    @('auto drawFunc = (win->flags', 'long originalPitch = widthFrom;' + $nl + '    surface = refit::fieldPixels(win->wID, surface, widthFrom, rect.left, rect.top, width, height);' + $nl + '    auto drawFunc = (win->flags'),
    @('if (!win->randY) return;', 'if (!win->randY) return;' + $nl + '    widthFrom = originalPitch;')
)
# A DirectInput release can be lost if the player switches to another
# application while holding a key. Use the existing sfall game window event.
Edit-RefitSource WinProc.cpp @(
    @('#include "WinProc.h"', '#include "WinProc.h"' + $nl + '#include "Bridge.h"'),
    @('(!reqGameQuit) ? fo::func::get_input() : VK_ESCAPE','(!reqGameQuit) ? refit::titleInput() : VK_ESCAPE'),
    @('void WinProc::SetWindowProc() {', 'unsigned long RefitMenuHook() { return (unsigned long)&main_menu_loop_hook; }' + $nl + 'void WinProc::SetWindowProc() {'),
    @('case WM_ACTIVATEAPP:', 'case WM_ACTIVATEAPP:' + $nl + '        refit::windowActivation(wParam != 0);')
)
# Keep sfall's barter offset correction after reading the command.
Edit-RefitSource Modules/BugFixes.cpp @(
    @('#include "BugFixes.h"', '#include "BugFixes.h"' + $nl + '#include "../Bridge.h"'),
    @('call fo::funcoffs::get_input_;', 'push ecx;' + $nl + '        push edx;' + $nl +
      '        call refit::barterInput;' + $nl + '        pop edx;' + $nl + '        pop ecx;')
)
# The map cursor and the GNW window manager use different coordinates
# when zoomed. Keep the native handling of hidden and transparent windows.
$windowAtMouse=@"
static fo::Window* __fastcall RefitWindowAtMouse(long x, long y, bool bypassTrans) {
    refit::screenCursor(x, y);
    return fo::util::GetTopWindowAtPos(x, y, bypassTrans);
}
"@
Edit-RefitSource Modules/Interface.cpp @(
    @('#include "Interface.h"', '#include "Interface.h"'+$nl+'#include "../Bridge.h"'),
    @('static __declspec(naked) void gmouse_bk_process_hook() {',$windowAtMouse+$nl+'static __declspec(naked) void gmouse_bk_process_hook() {'),
    @('call fo::util::GetTopWindowAtPos;', 'call RefitWindowAtMouse;')
)
$mapClip=@"
RECT visible = mapVisibleArea;
    refit::mapClip(visible.left, visible.top, visible.right, visible.bottom);
    return fo::func::mouse_click_in(visible.left, visible.top, visible.right, visible.bottom);
"@
Edit-RefitSource HRP/ViewMap/EdgeClipping.cpp @(
    @('#include "EdgeClipping.h"', '#include "EdgeClipping.h"'+$nl+'#include "../../Bridge.h"'),
    @('return fo::func::mouse_click_in(mapVisibleArea.left, mapVisibleArea.top, mapVisibleArea.right, mapVisibleArea.bottom);', $mapClip)
)
Edit-RefitSource InputFuncs.cpp @(
    @('if (middleMouseKey && MouseState.rgbButtons[2]) {', 'if (!refit::fieldMotion(MouseState.lX, MouseState.lY, (MouseState.rgbButtons[2] & 0x80) != 0) && middleMouseKey && MouseState.rgbButtons[2]) {'),
    @('#include "Modules\HookScripts\Common.h"', '#include "Modules\HookScripts\Common.h"' + $nl + '#include "Bridge.h"'),
    @('if (useScrollWheel) {', 'if (MouseState.lZ && refit::wheel(MouseState.lZ)) MouseState.lZ = 0;' + $nl + '        if (useScrollWheel) {'),
    @('std::memcpy(b, &MouseState, sizeof(DIMOUSESTATE));','if (refit::captureMouse()) MouseState.rgbButtons[0] = MouseState.rgbButtons[1] = 0;' + $nl + '        std::memcpy(b, &MouseState, sizeof(DIMOUSESTATE));'),
    # Leave peeks side-effect free. Return only events the engine is meant to
    # handle, preserving their order and the true keyboard scan codes.
    @('onInputLoop.invoke();','if (d & DIGDD_PEEK) return RealDevice->GetDeviceData(a, buf, count, d);' + $nl + '        onInputLoop.invoke();'),
    @('for (DWORD i = 0; i < *count; i++) {','DWORD total = *count; *count = 0;' + $nl + '            for (DWORD i = 0; i < total; i++) {'),
    @('HookCommon::KeyPressHook(&dxKey,', 'if (refit::key(dxKey,state != 0)) { keysDown[buf[i].dwOfs] = 0; continue; }' + $nl + '                HookCommon::KeyPressHook(&dxKey,'),
    @('onKeyPressed.invoke(buf[i].dwOfs, (state > 0));','onKeyPressed.invoke(buf[i].dwOfs, (state > 0));' + $nl + '                if (*count != i) buf[*count] = buf[i];' + $nl + '                ++(*count);')
)
# The sfall hooks still validate saving in combat, persist script state and
# restore addons on load. Refit only chooses the folder, mode and description.
$saveNow=@"
long RefitSaveNow() {
    long result=0;
    __asm {
        mov eax, 2;
        call SaveGame_hook;
        mov result, eax;
    }
    return result;
}
"@
Edit-RefitSource Modules/LoadGameHook.cpp @(
    @('#include "LoadGameHook.h"','#include "LoadGameHook.h"' + $nl + '#include "../Bridge.h"'),
    @('call fo::funcoffs::game_help_;','pushad;' + $nl +
      '        call refit::showFieldGuide;' + $nl + '        test al, al;' + $nl + '        popad;' + $nl +
      '        jnz guideDone;' + $nl + '        call fo::funcoffs::game_help_;' + $nl + '    guideDone:'),
    @('call fo::funcoffs::skilldex_select_;','call fo::funcoffs::skilldex_select_;' + $nl + '        push edx;' + $nl + '        push ecx;' + $nl + '        push eax;' + $nl + '        call refit::skillResult;' + $nl + '        pop ecx;' + $nl + '        pop edx;'),
    @('call fo::funcoffs::SaveGame_;','push eax;' + $nl + '        call refit::vaultSave;'),
    @('call fo::funcoffs::LoadGame_;','push eax;' + $nl + '        call refit::vaultLoad;'),
    @('call SaveGame2;','call SaveGame2;' + $nl + '        call refit::saveComplete;'),
    @('errorSave:', 'errorSave:' + $nl + '    refit::saveFailure();'),
    @('static bool LoadGame_Before() {',$saveNow+$nl+'static bool LoadGame_Before() {'),
    @('call fo::funcoffs::wmInterfaceInit_;','pushad;' + $nl + '        call refit::beforeTravel;' + $nl + '        popad;' + $nl + '        call fo::funcoffs::wmInterfaceInit_;')
)
Edit-RefitSource Modules/ExtraSaveSlots.cpp @(
    @('#include "ExtraSaveSlots.h"','#include "ExtraSaveSlots.h"' + $nl + '#include "../Bridge.h"'),
    @('if (quickSavePageCount > 0) {','if (refit::nativeSlots()) quickSavePageCount = 1;' + $nl + '    if (quickSavePageCount > 0) {'),
    @('CreateSaveComment(saveData[currSlot].comment, dontCheckSlot != 0);',
      'if (!refit::customTitle(saveData[currSlot].comment)) CreateSaveComment(saveData[currSlot].comment, dontCheckSlot != 0);')
)
$speedSetter=@"
void RefitSpeed(int percent) {
    multi = percent / 100.0f;
    SetKeyboardDelay();
}
"@
Edit-RefitSource Modules/SpeedPatch.cpp @(
    @('#include "SpeedPatch.h"','#include "SpeedPatch.h"' + $nl + '#include "../Bridge.h"'),
    @('void TimerInit() {', $speedSetter + $nl + 'void TimerInit() {')
)
# Dispatch Refit actions after the engine's mouse and keyboard poll, before
# the main/combat handler. All other input loops keep their own key codes.
Edit-RefitSource Modules/MainLoopHook.cpp @(
    @('#include "MainLoopHook.h"','#include "MainLoopHook.h"' + $nl + '#include "../Bridge.h"'),
    @('call fo::funcoffs::get_input_;','call fo::funcoffs::get_input_;' + $nl +
      '        push ecx;' + $nl + '        push edx;' + $nl + '        push eax;' + $nl +
      '        call refit::fieldInput;' + $nl + '        pop edx;' + $nl + '        pop ecx;')
)
# Only the outer map loop should handle a town entry. The town selector and
# encounter dialogs call get_input recursively and must receive normal input.
# Preserve the native appearance module's button logic in creation mode.
Edit-RefitSource Modules/HeroAppearance.cpp @(
    @('#include "HeroAppearance.h"', '#include "HeroAppearance.h"'+$nl+'#include "../Bridge.h"'),
    @('int button = fo::func::get_input();', 'int button = refit::editorInput();')
)
$info = @"
const void* RefitPerkInfo(int id) {
    return (id>=0 && id<fo::PERK_count && (perksEnable || perksReInit)) ? &perks[id] : nullptr;
}
void RefitAwards(void* object,AwardVisitor visit) {
    for (const auto& p:fakeTraits) if (IsOwnedFake(p.ownerId))
        visit(object,true,p.Level,p.Image,p.Name,p.Desc);
    for (const auto& p:fakePerks) if (p.Level && IsOwnedFake(p.ownerId))
        visit(object,false,p.Level,p.Image,p.Name,p.Desc);
}
"@
Edit-RefitSource Modules/Perks.cpp @(
    @('#include "Perks.h"', '#include "Perks.h"'+$nl+'#include "../Bridge.h"'),
    @('static DWORD __stdcall HaveFakePerks() {',$info+$nl+'static DWORD __stdcall HaveFakePerks() {')
)
$xp = @"
int RefitXP(int level,int vanilla) {
    if (!xpTable[1]) return vanilla;
    return level>0 && level<PC_LEVEL_MAX ? int(xpTable[level]) : -1;
}
"@
Edit-RefitSource Modules/Stats.cpp @(
    @('#include "Stats.h"', '#include "Stats.h"'+$nl+'#include "../Bridge.h"'),
    @('static DWORD xpTable[PC_LEVEL_MAX];','static DWORD xpTable[PC_LEVEL_MAX];'+$nl+$xp)
)
Edit-RefitSource Modules/Worldmap.cpp @(
    @('static float scriptMapMulti = 1.0f;', 'static float scriptMapMulti = 1.0f;' + $nl + 'double RefitTravelTime() { return mapMultiMod * scriptMapMulti; }'),
    @('#include "Worldmap.h"', '#include "Worldmap.h"' + $nl + '#include "../Bridge.h"'),
    @('jmp  fo::funcoffs::get_input_;', 'call fo::funcoffs::get_input_;' + $nl +
       '        push ecx;' + $nl + '        push edx;' + $nl + '        push eax;' + $nl +
       '        call refit::worldInput;' + $nl + '        pop edx;' + $nl + '        pop ecx;' + $nl + '        ret;')
)
# Let the original sfall price hook calculate the final offer prices. A sale
# to a party inventory still uses the player as negotiator, independent of bag.
$prices = @"
void RefitPrice(long& pc, long& npc) {
    auto* source=fo::var::obj_dude;
    auto* target=fo::var::target_stack[0];
    // Keep the player's negotiation skill separate from the final recipient
    // even when RP has no price script. No dummy global script is loaded.
    HookScripts::InjectingHook(HOOK_BARTERPRICE);
    if (HookScripts::HookHasScript(HOOK_BARTERPRICE)) {
        pc=lastTableCostPC=BarterPriceHook_Script(source,target,-1);
        npc=lastTableCostNPC=BarterPriceHook_Script(source,target,0);
    } else {
        pc=lastTableCostPC=fo::func::item_total_cost(fo::var::ptable);
        npc=lastTableCostNPC=fo::func::barter_compute_value(source,target);
    }
}
"@
Edit-RefitSource 'Modules/HookScripts/MiscHs.cpp' @(
    @('#include "MiscHs.h"','#include "MiscHs.h"'+$nl+'#include "../../Bridge.h"'),
    @('bool barterIsParty =','if (refit::pricingForHero()) source = fo::var::obj_dude;'+$nl+'    bool barterIsParty ='),
    @('void BarterPriceHook_GetLastCosts(', $prices+$nl+'void BarterPriceHook_GetLastCosts(')
)
# Read the thresholds installed through sfall's set_quest_failure_value.
$failure = @"
bool RefitQuestFailed(long globalVarNum,long value) {
    auto index=FindGVarQuestFailure(globalVarNum);
    return index>=0 && value>=questFailures[index].failureVal;
}
"@
Edit-RefitSource 'Modules/QuestList.cpp' @(, @('void QuestList::AddQuestFailureValue(', $failure+$nl+'void QuestList::AddQuestFailureValue('))
$macroFile = 'FalloutEngine/Functions_def.h'
$wrappers = [IO.File]::ReadAllText("$src/$macroFile",[Text.Encoding]::Latin1)
Write-RefitSource "$dest/$macroFile" ($wrappers + $nl + '#include "../EngineCalls.inc"' + $nl) ([Text.Encoding]::Latin1)
foreach ($unit in Get-ChildItem "$root/engine" -File | Where-Object Extension -In '.cpp','.h','.inc') {
    if ((Test-Path -LiteralPath "$src/$($unit.Name)")) { throw "Conflict with sfall file $($unit.Name)" }
    Write-RefitSource "$dest/$($unit.Name)" ([IO.File]::ReadAllText($unit.FullName)) ([Text.UTF8Encoding]::new($false))
}
$log = "$work/build-native.log"
$oldDir = $env:DXSDK_DIR
$oldCL = $env:CL
try {
    $env:DXSDK_DIR = "$work\DXSDK\DXSDK_Jun2010\"
    $env:CL = '/MP6 /Zc:strictStrings- /wd4005'
    & "$vs/MSBuild/Current/Bin/MSBuild.exe" "$dest/ddraw.sln" /nologo /t:Build /p:Configuration=Release /p:Platform=Win32 /p:PlatformToolset=v143 /p:WindowsTargetPlatformVersion=10.0 /p:PostBuildEventUseInBuild=false /verbosity:minimal *> $log
    if ($LASTEXITCODE) {
        Get-Content $log | Select-String -Pattern 'error|ошибка' | Select-Object -First 6 | ForEach-Object Line
        Get-Content $log -Tail 5
        throw "Native build failed. See $log"
    }
} finally {
    $env:DXSDK_DIR = $oldDir
    $env:CL = $oldCL
}
$dll = "$dest/Release/ddraw.dll"
. "$PSScriptRoot/NativeFiles.ps1"
$package = Join-Path $root 'build/native'
$null = [IO.Directory]::CreateDirectory($package)
Copy-Item -LiteralPath $dll -Destination "$package/ddraw.dll" -Force
@('[Profile]','Native=1','FitWindow=1','','[Diagnostics]','ScreenLog=0','','[Extras]','GrowthPreview=0') |
    Set-Content -LiteralPath "$package/Refit.ini" -Encoding ascii
$stamp = Get-RefitBuildStamp $root
[ordered]@{
    format=1
    target='Fallout 2 1.02d'
    sfall='4.5.2'
    sources=$stamp
    library=(Get-FileHash -LiteralPath $dll).Hash
    settings=(Get-FileHash -LiteralPath "$package/Refit.ini").Hash
} | ConvertTo-Json | Set-Content -LiteralPath "$package/build.json" -Encoding utf8NoBOM
if ($Install) { & "$PSScriptRoot/Install-Native.ps1" -Profile $Profile }
Get-Item "$package/ddraw.dll" | Select-Object FullName,Length
