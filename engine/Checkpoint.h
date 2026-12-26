// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace refit {
extern bool enabled,bypass,inFrame;
void startScreen(Screen kind);
void detach(bool restore);
void paint();
struct SavePolicy {
    bool onArrival=true,onCombat=true,onTravel=true,timer=true;
    int interval=15,autoLimit=10,quickLimit=5;
};
SavePolicy savePolicy;
enum Reason { NoReason, EnterLocation, EndCombat, BeforeTravel, Interval };
struct Schedule {
    DWORD play=0,elapsed=0,sinceSave=0,last=0,requested=0,defer=0;
    Reason pending=NoReason;
    int previousMap=-1;
    bool running=false;
    void reset(int seconds,DWORD now){
        *this=Schedule{};running=true;last=now;
        play=std::min(4200000,std::max(0,seconds))*1000u;
    }
    void update(DWORD now,bool playing) {
        if(!running)return;
        auto delta=now-last;last=now;
        // No accumulation from a suspended or background game process.
        if(!playing || delta>2500)return;
        play=std::min<DWORD>(4200000000u,play+delta);
        elapsed+=delta;sinceSave+=delta;
        if(!pending && savePolicy.timer && elapsed>=DWORD(savePolicy.interval)*60000u)request(Interval,now);
    }
    bool allowed(Reason why)const {
        return why==EnterLocation?savePolicy.onArrival:why==EndCombat?savePolicy.onCombat:
            why==BeforeTravel?savePolicy.onTravel:why==Interval?savePolicy.timer:false;
    }
    void request(Reason why,DWORD now){
        if(!running || !allowed(why))return;
        // Nearby triggers refer to the same stable checkpoint.
        if(sinceSave<45000 && why!=Interval)return;
        if(pending && why==Interval)return;
        pending=why;requested=now;
        defer=why==EnterLocation?2200:why==EndCombat?1100:0;
    }
    void visited(int map,DWORD now){
        if(previousMap!=-1 && map!=previousMap)request(EnterLocation,now);
        previousMap=map;
    }
    bool ready(DWORD now,bool safe){
        if(pending && (!allowed(pending) || (pending!=Interval && now-requested>90000)))pending=NoReason;
        return pending && safe && now-requested>=defer;
    }
    void written(){pending=NoReason;elapsed=sinceSave=0;}
};
bool nativeSlots(){return GetPrivateProfileIntA("Profile","Native",0,".\\Refit.ini")==1;}
bool checkpointBlocked();
struct SaveSession {
    Schedule time;
    int run=0,loaded=0,resumeSlot=0,writing=0,kind=0,token=0;
    bool automatic=false,error=false,activeWrite=false,manualPick=false;
    DWORD noticeAt=0;
    bool noticeOk=false;
    Str title,notice;
    void notify(Str text,bool ok){
        notice=text;noticeAt=nowMs();noticeOk=ok;
        logbook.add(text,ok?green:red);
        if(diagnostics)trace("archive "+text);
    }
    static int unique(){
        static unsigned sequence=0;
        FILETIME f;GetSystemTimeAsFileTime(&f);
        return 1+int((f.dwLowDateTime^(f.dwHighDateTime*31u)^(++sequence*9871u)^nowMs())%2147483646u);
    }
    void begin(int number){
        loaded=number;
        if(catalogue.root.empty())catalogue.read();
        auto* s=catalogue.get(number);
        int saved=sfall::GetGlobalVar("RftRun03");
        bool restored=s && s->kind!=Legacy && s->run==saved && saved>0;
        run=restored?saved:unique();
        if(!restored)while(catalogue.latest(run))run=unique();
        sfall::SetGlobalVar("RftRun03",run);
        time.reset(restored?sfall::GetGlobalVar("RftPlay3"):0,nowMs());
        time.previousMap=mapNo();notice.clear();
        // Starting an unsaved run must not replace the last usable Continue.
        if(number>0)catalogue.remember(run,restored?0:number);
    }
    void reset(){
        time=Schedule{};loaded=run=resumeSlot=0;notice.clear();
    }
    bool canAuto(bool travel=false)const {
        if(!enabled || !run || !time.running || activeWrite || !sfall::IsGameLoaded() ||
           ui.kind!=Screen::None || world::game_user_wants_to_quit || world::loadingGame ||
           world::combat_end_due_to_load || world::anim_in_anim_stop || sfall::GetLoopFlags() ||
           !inLocation() || inFight() || player()->critter.health<=0 ||
           (player()->critter.damageFlags&0x83) || !game::wmMapIdxIsSaveable(mapNo()))return false;
#ifndef REFIT_PREVIEW
        if(sfall::LoadGameHook::IsMapLoading())return false;
#endif
        return travel || (!checkpointBlocked() && !game::anim_busy(player()) && !game::game_ui_is_disabled() && !game::map_bk_processes_are_disabled());
    }
    void checkpoint(DWORD now,bool travel=false){
        if(!time.pending || !time.ready(now,canAuto(travel)))return;
        automatic=true;
        time.pending=NoReason;
        auto result=sfall::RefitSaveNow();
        automatic=false;
        if(result!=1){
            time.elapsed=0;
            if(!noticeAt || nowMs()-noticeAt>1000)notify(tr("Не удалось сохранить игру","Could not save the game"),false);
        }
    }
    void tick(DWORD now){
        if(!time.running || automatic || activeWrite)return;
        auto m=sfall::GetLoopFlags();
        time.update(now,(m&(sfall::SAVEGAME|sfall::LOADGAME|sfall::ESCMENU|sfall::OPTIONS|sfall::PAUSEWIN|sfall::HELP))==0);
        if(!m && inLocation() && mapNo()>=0)time.visited(mapNo(),now);
    }
    void idle(long native){
        // Only the top-level game input loop may perform a scheduled write.
        // A keyboard device can also be polled inside scripts and native menus.
        if(native==-1 && time.pending && time.pending!=BeforeTravel && !automatic && !activeWrite)
            checkpoint(nowMs());
    }
};
SaveSession session;
void beforeTravel(){
    if(!enabled || !session.canAuto(true))return;
    auto now=nowMs();
    session.time.request(BeforeTravel,now);
    if(session.time.pending==BeforeTravel)session.checkpoint(now,true);
}
bool customTitle(char* text){
    if(!enabled || !session.activeWrite || !session.writing)return false;
    std::memset(text,0,30);std::memcpy(text,session.title.c_str(),std::min<size_t>(session.title.size(),29));
    return true;
}
void saveFailure(){if(session.activeWrite)session.error=true;}
void saveComplete(){
    if(!session.activeWrite)return;
    auto& a=session;
    a.activeWrite=false;
    if(!a.error && catalogue.completed(a.writing,a.run,a.kind,a.token)){
        catalogue.remember(a.run);
        a.time.written();
        a.notify(a.kind==Automatic?tr("Автосохранение","Autosave"):a.kind==Quick?tr("Быстрое сохранение","Quicksave"):tr("Игра сохранена","Game saved"),true);
    }else a.notify(tr("Не удалось проверить запись. Ячейка защищена.","Unable to verify this save. Slot protected."),false);
    a.writing=0;
}
} // namespace refit
