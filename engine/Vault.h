// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace refit {
// Run inside the game's own save/load hooks. LSGameStart/End suspend the
// simulation, manage fonts, snapshot and cursor. The only game change between
// them is selection. File I/O happens after the selector is closed.
int pickSlot(bool writing,long mode){
    if(inFrame || screenW()<800 || screenH()<480)return 0;
    int style=writing?0:(mode==0?3:2);
    if(ui.kind!=Screen::None)detach(true);
    if(game::LSGameStart(style)==-1)return 0;
    bypass=false;
    saveView.prepare(writing,session.run);
    startScreen(Screen::Saves);
    if(current==&saveView)paint();
    while(current==&saveView && !saveView.finished && !world::game_user_wants_to_quit && ui.surface.ready()) {
        if(game::get_input()==27)saveView.cancel();
        Sleep(1);
    }
    int n=saveView.finished && !world::game_user_wants_to_quit?saveView.choice:0;
    if(current==&saveView)detach(false);
    saveView.picking=false;
    game::LSGameEnd(style);
    return n;
}
long __stdcall vaultSave(long mode){
    if(!enabled)return game::SaveGame(mode);
    auto& s=session;
    if(s.activeWrite || !player() || !sfall::IsGameLoaded() || world::loadingGame)return 0;
    if(!s.run)s.begin(0);
    catalogue.setPath();
    if(GetFileAttributesA(catalogue.root.c_str())==INVALID_FILE_ATTRIBUTES)CreateDirectoryA(catalogue.root.c_str(),nullptr);
    catalogue.read();
    int kind=mode!=2?Manual:s.automatic?Automatic:Quick;
    int n=kind==Manual?pickSlot(true,mode):catalogue.next(s.run,kind,
        kind==Quick?savePolicy.quickLimit:savePolicy.autoLimit);
    if(!n && kind==Manual)return 0;
    if(!n || !catalogue.safe(n,s.run,kind,kind==Manual && saveView.stage==2)) {
        s.notify(n?tr("Слот был изменен. Сохранение отменено","Slot changed. Save canceled"):tr("Нет свободного слота","No empty slot"),false);return 0;
    }
    int page=(n-1)/10*10,row=(n-1)%10;
    sfall::ExtraSaveSlots::SetQuickSaveSlot(page,row,1);
    sfall::ExtraSaveSlots::SetSaveSlot(page,row);
    if(sfall::ExtraSaveSlots::GetQuickSavePage()!=page || sfall::ExtraSaveSlots::GetSaveSlot()!=n-1)return 0;
    s.title=kind==Manual?saveView.description:kind==Quick?tr("Быстрое сохранение","Quicksave"):tr("Автосохранение","Autosave");
    s.writing=n;s.kind=kind;s.token=SaveSession::unique();
    s.activeWrite=true;s.error=false;
    sfall::SetGlobalVar("RftRun03",s.run);
    sfall::SetGlobalVar("RftSlot3",n);
    sfall::SetGlobalVar("RftKind3",kind);
    sfall::SetGlobalVar("RftMark3",s.token);
    sfall::SetGlobalVar("RftLvl02",game::stat_pc_get(fo::PCSTAT_level));
    sfall::SetGlobalVar("RftPlay3",int(s.time.play/1000));
    world::quick_done=1;
    long rc=game::SaveGame(2);
    world::quick_done=0;
    if(rc!=1){
        s.activeWrite=false;s.writing=0;
        s.notify(tr("Ошибка сохранения","Save failed"),false);
    }
    return rc;
}
long __stdcall vaultLoad(long mode){
    if(!enabled)return game::LoadGame(mode);
    if(session.activeWrite || world::loadingGame)return 0;
    int n=session.resumeSlot;
    session.resumeSlot=0;
    catalogue.read();
    if(mode==2 && !n){
        if(auto* recent=catalogue.latest(session.run,Quick))n=recent->number;
    }
    if(!n)n=pickSlot(false,mode);
    auto* selected=catalogue.get(n);
    if(!selected || !plainFile(catalogue.folder(n),true) || selected->stamp!=fileStamp(catalogue.saveFile(n)))return 0;
    sfall::ExtraSaveSlots::SetSaveSlot((n-1)/10*10,(n-1)%10);
    if(sfall::ExtraSaveSlots::GetSaveSlot()!=n-1)return 0;
    world::quick_done=1;
    long rc=game::LoadGame(2);
    world::quick_done=0;
    if(rc==1)session.begin(n);
    return rc;
}
} // namespace refit
