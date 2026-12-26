// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace refit {
// 1.02d starts the editor by choosing a perk, then enters its sheet
// event loop. Nothing is replaced in the creator or the level-up prompt.
bool sheetAllowed(){
    return enabled && !deck.off && !recordView.skip &&
        (sfall::GetLoopFlags()&sfall::CHARSCREEN) && world::getInt(0x5709D0)==0 && player();
}
int sheetCommand(){
    auto& v=recordView;
    int result=v.command;v.command=-1;
    if(result=='+' || result=='-'){
        int skill=v.train;v.train=-1;
        if(!v.canTrain(skill,result=='+'))return -1;
        // Only change the two native selection cursors. The original slider
        // routine enforces costs, maximum skill, starting value and rollback.
        world::setInt(0x51852C)=skill;
        world::setInt(0x5707D0)=61+skill;
        v.redraw=true;
    }else if(result==500 || result==501 || result==502){
        v.armed=false;
        detach(true);
    }
    return result;
}
#ifndef REFIT_PREVIEW
long __stdcall editorInput(){
    auto& v=recordView;
    if(!sheetAllowed() || inFrame)return game::get_input();
    if(!v.armed){
        v.original=int(world::edit_win);
        v.armed=true;
        if(!v.available()){v.armed=false;return game::get_input();}
    }
    if(v.redraw && current==&v)v.reload();
    auto original=game::get_input();
    if(current!=&v)return original;
    if(world::game_user_wants_to_quit)v.command=502;
    return sheetCommand();
}
REFIT_INPUT_POLL(sheetPoll,editorInput)
void installRecord(){
    // If HeroAppearance is active its source calls editorInput from its
    // own event handler instead, so creation still reaches CheckCharButtons.
    if(atCall(0x431E9D,fo::funcoffs::get_input_))sfall::HookCall(0x431E9D,sheetPoll);
}
#endif
} // namespace refit
