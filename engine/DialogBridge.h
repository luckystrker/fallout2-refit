// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace refit {
void detach(bool restore);
bool needReply=true;
long extraChoice=-1;
// The engine is about to delete its reply windows and slide the original
// controls away. They must stay hidden even if a script just showed them.
// A handoff to barter or to the native controls uses resumeDialogue instead.
void finishReplies(){
    conversation.armed=false;
    needReply=true;extraChoice=-1;
    if(current!=&conversation)return;
    for(auto& hidden:ui.hidden){
        auto* w=lookup(hidden.first);
        if(w && w==hidden.second && !(w->flags&fo::WinFlags::Hidden))game::win_hide(hidden.first);
    }
    detach(false);
}
void clearConversation(){
    finishReplies();
    conversation=Conversation{};
}
void resumeDialogue(){
    conversation.armed=false;
    needReply=true;extraChoice=-1;
    if(current==&conversation)detach(true);
}
#ifndef REFIT_PREVIEW
static __declspec(naked) void resolveReply(){
    __asm {
        cmp extraChoice, 0
        jl standard
        mov eax, extraChoice
        mov extraChoice,-1
standard:
        jmp fo::funcoffs::gdProcessChoice_
    }
}
static __declspec(naked) void endReplies(){
    __asm {
        pushad
        call finishReplies
        popad
        jmp fo::funcoffs::gdProcessExit_
    }
}
bool prepareDialogue(){
    auto& t=conversation;
    auto* actor=world::dialog_target;
    if(!actor || world::dialogue_state!=1 || world::getInt(FO_VAR_dialogue_switch_mode)!=0)return false;
    int count=world::getInt(0x5186D8);
    if(count<1 || count>30)return false;
    if(actor->id!=t.actor){t.actor=actor->id;t.memory.clear();needReply=true;}
    t.backdrop=int(world::dialogueBackWindow);
    t.controls=world::getInt(FO_VAR_dialogueWindow);
    t.reply=world::getInt(0x5186E4);
    t.choices=world::getInt(0x5186E8);
    t.ally=world::getInt(FO_VAR_dialog_target_is_party)!=0;
    if(!t.armed || needReply || count!=int(t.answers.size())){
        t.speaker=nameOf(actor);
        fo::Proto* proto=nullptr;
        t.barter=actor->IsCritter() && util::GetProto(actor->protoId,&proto) && (proto->critter.critterFlags&2);
        t.stage(spokenText(reinterpret_cast<const char*>(0x58F4E4)),
                reinterpret_cast<const DialogChoice*>(0x58FF70),count,game::perk_level(player(),22)>0);
        if(!t.ally)survey.observeTrade(actor,t.speaker,t.words);
        t.armed=true;needReply=false;
        if(current==&t){ui.events.clear();ui.pressed={};ui.previous={};t.arrange();t.capture();}
    }
    return t.available();
}
// Run only inside the engine's reply loop. External script choices, reactions,
// video, inventory pricing and disposition are all resolved by the game.
long __stdcall dialogInput(){
    auto& t=conversation;
    if(!enabled || inFrame || t.skip || !(sfall::GetLoopFlags()&sfall::DIALOG))return game::get_input();
    if(!prepareDialogue()){
        if(t.armed)resumeDialogue();
        return game::get_input();
    }
    auto pass=game::get_input();
    if(current!=&t){
        t.armed=false;
        return pass;
    }
    if(world::game_user_wants_to_quit || world::dialogue_state!=1 ||
        world::getInt(FO_VAR_dialogue_switch_mode)!=0){
        resumeDialogue();return pass;
    }
    auto action=t.pending;
    if(action==Conversation::Trade){
        resumeDialogue();
        return 'b';
    }
    if(t.confirm(world::getInt(0x5186D8))){
        needReply=true;
        // Vanilla accepts '1'..'9' even when a script supplied >9 choices.
        // Use the validated row at the actual choice call after native paging.
        extraChoice=action>8?action:-1;
        return 49+(action>8?0:action);
    }
    if(action>=0)needReply=true;
    return -1;
}
REFIT_INPUT_POLL(replyPoll,dialogInput)
void installDialog(){
    if(!atCall(0x44662A,fo::funcoffs::get_input_) ||
       !atCall(0x44687A,fo::funcoffs::gdProcessChoice_) ||
       !atCall(0x4468C3,fo::funcoffs::gdProcessExit_))return;
    sfall::HookCall(0x44662A,replyPoll);
    sfall::HookCall(0x44687A,resolveReply);
    sfall::HookCall(0x4468C3,endReplies);
}
#endif
} // namespace refit
