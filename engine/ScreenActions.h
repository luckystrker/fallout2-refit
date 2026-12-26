// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace refit {
// An engine key like 't' or Enter must not change meaning under Caps Lock,
// held Ctrl/Alt or a custom layout. Submit once, to the matching native loop.
// Keep the request in the panel: a reset or fallback discards it.
bool routedMenu=false,routedTrade=false,routedPause=false,routedOptions=false,routedArea=false;
bool routesAction(Screen k){
    return (k==Screen::Title && routedMenu) || (k==Screen::Trade && routedTrade) ||
        (k==Screen::Pause && routedPause) || (k==Screen::Settings && routedOptions) ||
        (k==Screen::Area && routedArea);
}
void requestAction(int native,int fallbackScan){
    if(diagnostics)trace("command "+statsPair(int(ui.kind),native)+" routed="+num(routesAction(ui.kind)));
    if(routesAction(ui.kind))ui.reply=native;
    else sfall::TapKey(fallbackScan);
}
long nativeAction(Screen expected,long original){
    if(ui.kind!=expected || !routesAction(expected))return original;
    if(world::game_user_wants_to_quit){ui.reply=-1;return original;}
    if(ui.reply<0)return original;
    int out=ui.reply;
    if(diagnostics)trace("handled "+statsPair(int(expected),out));
    ui.reply=-1;
    return out;
}
long __stdcall titleInput(){return nativeAction(Screen::Title,game::get_input());}
long __stdcall barterInput(){return nativeAction(Screen::Trade,game::get_input());}
#ifndef REFIT_PREVIEW
long __stdcall prefsInput(){return nativeAction(Screen::Settings,game::get_input());}
long __stdcall optionInput(){return nativeAction(Screen::Pause,game::get_input());}
long __stdcall locationInput(){return nativeAction(Screen::Area,game::get_input());}
static __declspec(naked) void prefsPoll(){
    __asm {
        push ecx
        push edx
        call prefsInput
        pop edx
        pop ecx
        retn
    }
}
static __declspec(naked) void optionPoll(){
    __asm {
        push ecx
        push edx
        call optionInput
        pop edx
        pop ecx
        retn
    }
}
static __declspec(naked) void locationPoll(){
    __asm {
        push ecx
        push edx
        call locationInput
        pop edx
        pop ecx
        retn
    }
}
void installScreenActions(){
    // sfall skips WinProc::init with Mash's external HRP. Reuse its menu
    // callback in that case without changing the active window procedure.
    // Never overwrite an existing third-party input handler.
    DWORD menuHook=sfall::RefitMenuHook();
    if(atCall(0x481B2A,fo::funcoffs::get_input_))
        sfall::HookCall(0x481B2A,reinterpret_cast<void*>(menuHook));
    routedMenu=atCall(0x481B2A,menuHook);
    routedTrade=true;
    if(atCall(0x4907C8,fo::funcoffs::get_input_)){
        sfall::HookCall(0x4907C8,prefsPoll);routedOptions=true;
    }
    if(atCall(0x48FC8A,fo::funcoffs::get_input_)){
        sfall::HookCall(0x48FC8A,optionPoll);routedPause=true;
    }
    if(atCall(0x41BAC3,fo::funcoffs::get_input_)){
        sfall::HookCall(0x41BAC3,locationPoll);routedArea=true;
    }
    if(diagnostics)trace("routes menu="+num(routedMenu)+" pause="+num(routedPause)+
                         " options="+num(routedOptions)+" map="+num(routedArea));
}
#endif
} // namespace refit
