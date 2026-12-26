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
void prepareTitle();
void releaseTitle();
// Both calls keep Fallout's original handling of the bitmap. Put Refit
// over it before the engine fades in its palette, and remove it before the
// native window can be recycled by the intro, load or character selector.
static __declspec(naked) void titleShown(){
    __asm {
        call fo::funcoffs::win_show_
        pushad
        call prepareTitle
        popad
        retn
    }
}
static __declspec(naked) void titleHidden(){
    __asm {
        pushad
        call releaseTitle
        popad
        jmp fo::funcoffs::win_hide_
    }
}
long __stdcall prefsInput(){return nativeAction(Screen::Settings,game::get_input());}
long __stdcall optionInput(){return nativeAction(Screen::Pause,game::get_input());}
long __stdcall locationInput(){return nativeAction(Screen::Area,game::get_input());}
REFIT_INPUT_POLL(prefsPoll,prefsInput)
REFIT_INPUT_POLL(optionPoll,optionInput)
REFIT_INPUT_POLL(townPoll,townInput)
REFIT_INPUT_POLL(locationPoll,locationInput)
// At this one 1.02d call site EDI and EBP are the world coordinates
// just calculated from the mouse. Supply the party's position for a
// confirmed entry only. No changes to the cursor, the global button state,
// background map, travel or encounter scripts. Fallout still chooses the map.
static bool markerRequest(){return current==&worldView && worldView.releaseMarker();}
static __declspec(naked) void markerPoll(){
    __asm {
        pushad
        call markerRequest
        test al,al
        popad
        jz original
        mov edi,dword ptr ds:[FO_VAR_world_xpos]
        mov ebp,dword ptr ds:[FO_VAR_world_ypos]
        mov eax,16
        retn
original:
        jmp fo::funcoffs::mouse_get_buttons_
    }
}
// Do not show a red blocked-scroll arrow when a Refit button is outside
// the old 640 x 480 window. Other screens keep their own cursor decisions.
static bool chartActive(){return current==&worldView;}
static __declspec(naked) void chartCursor(){
    __asm {
        pushad
        call chartActive
        test al,al
        popad
        jz useOriginal
        mov eax,1
useOriginal:
        jmp fo::funcoffs::gmouse_set_cursor_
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
    bool fade=atCall(0x481A63,fo::funcoffs::win_show_) && atCall(0x481A38,fo::funcoffs::win_hide_);
    if(fade){
        sfall::HookCall(0x481A63,titleShown);
        sfall::HookCall(0x481A38,titleHidden);
    }
    routedTrade=true;
    if(atCall(0x4907C8,fo::funcoffs::get_input_)){
        sfall::HookCall(0x4907C8,prefsPoll);routedOptions=true;
    }
    if(atCall(0x48FC8A,fo::funcoffs::get_input_)){
        sfall::HookCall(0x48FC8A,optionPoll);routedPause=true;
    }
    if(atCall(0x4BFEC8,fo::funcoffs::mouse_get_buttons_)){
        sfall::HookCall(0x4BFEC8,markerPoll);markerRouting=true;
    }
    if(atCall(0x4C33FE,fo::funcoffs::gmouse_set_cursor_))sfall::HookCall(0x4C33FE,chartCursor);
    if(atCall(0x4C48C0,fo::funcoffs::get_input_)){
        sfall::HookCall(0x4C48C0,townPoll);townRouting=true;
    }
    if(atCall(0x41BAC3,fo::funcoffs::get_input_)){
        sfall::HookCall(0x41BAC3,locationPoll);routedArea=true;
    }
    if(diagnostics)trace("routes menu="+num(routedMenu)+" pause="+num(routedPause)+
                         " fade="+num(fade)+" options="+num(routedOptions)+" map="+num(routedArea)+" town="+num(townRouting)+" marker="+num(markerRouting));
}
#endif
} // namespace refit
