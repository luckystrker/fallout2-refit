// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace scene {
using namespace refit;
void beginView(Screen k,int w=1280,int h=720) {
    world::scr_size.offx=w-1;world::scr_size.offy=h-1;
    current=viewFor(k);
    check(current!=nullptr,"Registered controller");
    auto size=current->layout();
    begin(k,size.w,size.h);ui.background.reset(size.w,size.h);
    current->init();
}
void show(const Str& name) {
    Font font;
    ui.areas.clear();
    canvas()=ui.background;
    current->draw();
    if(current->showHints())ui.tooltip();
    save(name);
}
void press(int key,bool ctrl=false,bool shift=false,bool alt=false) {
    process({0,key,0,0,ctrl,shift,alt});
}
void choose(Act a,bool twice=false,bool right=false) {
    auto it=std::find_if(ui.areas.rbegin(),ui.areas.rend(),[&](const Hotspot& h){return h.enabled && h.action==a;});
    check(it!=ui.areas.rend(),"Missing action "+statsPair(int(a.v),a.n));
    int x=it->box.cx(),y=it->box.cy();
    check(ui.hit(x,y).action==a,"Hitbox occluded by another action");
    preview::mx=ui.surface.rect.x+x*ui.surface.rect.w/canvas().w;
    preview::my=ui.surface.rect.y+y*ui.surface.rect.h/canvas().h;
    ui.previous=twice?a:Act{};ui.lastClick=nowMs();
    process({1,int(right),x,y});process({2,int(right),x,y});
    ui.over={};ui.tip.clear();ui.mx=ui.my=-1;
}
void checkRecords(long* vars){
    // Exercise every record using the local game directory / DAT text,
    // then restore the test variables. Nothing is written to saved games.
    std::vector<int> flags;
    gameLines("data\\holodisk.txt",[&](const char* row){
        int gv=-1;
        if(sscanf_s(row," %d",&gv)==1 && gv>=0 && gv<4096)flags.push_back(gv);
    });
    check(!flags.empty(),"Read archived holodisk table");
    std::map<int,long> old;
    for(int gv:flags){old.emplace(gv,vars[gv]);vars[gv]=0;}
    auto& a=pipView.archive;
    a.init();
    check(a.records.size()==2,"Only movies before the first disk is read");
    vars[flags.front()]=1;a.init();
    check(a.records.size()==3 && !a.document.empty() && a.records[0].movie<0,"Only discovered documents appear");
    show("holodisk");
    for(int gv:flags)vars[gv]=1;
    a.init();
    check(a.records.size()==flags.size()+2,"Archive merges all known texts and viewed movies");
    for(int i=0;i<int(flags.size());i++){
        a.select(i);
        check(!a.document.empty() && a.document.find("**END-")==Str::npos,"Archived disk body "+num(i));
    }
    a.select(int(flags.size()));a.watch();check(preview::movieCode==1,"Document count does not affect video index");
    for(auto& oldValue:old)vars[oldValue.first]=oldValue.second;
    a.init();
}
void sharedProgress(long* vars){
    const int code=454,old=vars[code];vars[code]=0;
    auto savedLog=logbook;auto savedVars=preview::prefs;preview::prefs.clear();
    quests=Quests{};quests.load();logbook=EventLog{};
    std::vector<Mission*> tasks;
    for(auto& q:quests.entries)if(q.gvar==code)tasks.push_back(&q);
    check(tasks.size()==4,"RP multi-step series");
    for(int n=1;n<=7;++n){
        vars[code]=n;quests.scan(true);
        int expected=0;
        for(auto* q:tasks){
            if(n<q->show){
                check(!q->state && !q->unread() && q->title().empty() && !pref('E',q->textId),"No title or notification for a hidden step");
            }else{
                int event=n>=q->done?2:1;
                check(q->state==event && (pref('E',q->textId)&7)==event,"Step retains its own status and history");
                if(n==q->show || n==q->done)++expected;
            }
        }
        check(quests.unread==expected && int(logbook.entries.size())==expected,"Notify only changed steps once "+num(n)+"   expected "+num(expected)+"   got "+statsPair(quests.unread,int(logbook.entries.size())));
        for(auto* q:tasks)quests.markRead(*q);
        logbook=EventLog{};
    }
    vars[code]=old;preview::prefs=savedVars;logbook=savedLog;quests=Quests{};quests.load();
}
void book() {
    preview::loadMsg(8,"map");preview::loadMsg(12,"quests");preview::loadMsg(11,"pipboy");
    check(!msg(8,1502).empty() && !msg(12,100).empty(),"RP localization");
    static long vars[4096]{};
    world::game_global_vars=vars;world::num_game_global_vars=4096;world::WorldMapCurrArea=2;
    world::fallout_game_time=8*36000+34*600;
    quests.load();
    check(quests.entries.size()>=100,"Read the RP quest catalog");
    int index=-1,secret=-1,fail=-1;
    int n=0;
    for(int i=0;i<int(quests.entries.size());i++) {
        auto& q=quests.entries[i];
        if(q.place==2 && q.show>0 && q.done>q.show+1 && index<0){index=i;continue;}
        if (q.place>6 && q.show>0) {secret=i;break;}
        if (q.place==2 && q.show>0 && fail<0){fail=i;continue;}
        if ((q.place==0 || q.place==2 || q.place==3) && n<12) {
            vars[q.gvar]=q.show;n++;
        }
    }
    check(index>=0 && secret>=0 && fail>=0,"Quest test data");
    beginView(Screen::Journal);
    auto& j=pipView.journal;
    check(!j.selection() || !j.selection()->unread(),"No invented history");
    quests=Quests{};logbook=EventLog{};
    preview::prefs.clear();quests.load();
    check(!quests.unread && logbook.entries.empty(),"First load");
    auto& q=quests.entries[index];
    auto& hidden=quests.entries[secret];
    check(!hidden.state && hidden.title().empty(),"Hidden title access");
    j.query=msg(12,hidden.textId);j.filter=0;j.collect();
    check(!j.selection(),"Search cannot reveal an undiscovered mission");
    j.query.clear();j.filter=1;
    vars[q.gvar]=q.show;quests.scan(true);
    check(quests.unread==1 && q.unread() && q.recent(),"Discovered mission");
    world::fallout_game_time+=4*36000+13*600;
    vars[q.gvar]++;quests.scan(true);
    check(quests.unread==1 && logbook.entries.size()==2 && (pref('E',q.textId)&7)==4,"Updated event");
    j.collect();j.focus(index,false);j.toggleFav();
    show("pipboy");
    check(q.favorite(),"Favorite");
    choose({Verb::Filter,4});show("favorites");
    check(j.selection()==&q,"Pinned mission");
    choose({Verb::Select,index});check(!quests.unread,"Read flag");
    vars[q.gvar]=q.done;quests.scan(true);
    check(q.state==2 && q.unread(),"Completed");
    auto& other=quests.entries[fail];preview::failures[other.gvar]=other.show+1;
    vars[other.gvar]=other.show+1;quests.scan(true);
    check(other.state==3,"Failure threshold");
    j.filter=3;j.collect();check(j.selection()==&other,"Failed filter");
    j.filter=6;j.collect();
    check(std::all_of(j.list.begin(),j.list.end(),[](auto l){return l.place==2;}),"Current location");
    j.filter=5;j.collect();
    check(j.list.size()==3,"Recent only");
    int oldCount=int(logbook.entries.size());
    quests=Quests{};quests.load();
    check(logbook.entries.size()==oldCount && quests.unread==2,"History survives a reload");
    beginView(Screen::Journal,800,600);
    j.filter=0;j.focus(index);j.collect();j.focus(index);show("journal-small");
    check(std::none_of(ui.areas.begin(),ui.areas.end(),[](const auto& area){
        return area.action.v==Verb::Filter && area.action.n<5 && !area.hint.empty() &&
            area.hint==questFilters[area.action.n] && widthOf(area.hint)<=area.box.w-4;
    }),"Do not cover the journal with duplicate full filter captions");
    choose({Verb::Page,1});show("atlas");
    if(!pipView.maps.known.empty()) {
        check(pipView.maps.hasMap,"Read the private automap database");
        int previousMap=world::map_number,previousFloor=world::map_elevation;
        OldMap last=pipView.maps.known.back();
        world::map_number=last.map;world::map_elevation=last.level;
        Atlas nearby;nearby.init();
        check(nearby.active==int(nearby.known.size())-1 && nearby.hasMap,
            "Open the explored map at the current elevation");
        world::map_number=previousMap;world::map_elevation=previousFloor;
        for(int i=0;i<int(pipView.maps.known.size());i++) {
            pipView.maps.choose(i);
            check(pipView.maps.hasMap,"Decode archived map "+num(i));
        }
    }
    Atlas broken;check(!broken.unpack({0,1}),"Reject truncated LZSS");
    choose({Verb::Page,2});show("archive");
    checkRecords(vars);
    choose({Verb::Page,3});show("rest");
    choose({Verb::Button,7});check(preview::restCode==11 && !ui.lock,"Alarm selected duration");
    auto before=player()->critter.health;
    player()->critter.health=stat(player(),7);
    show("rest-full");
    check(std::any_of(ui.areas.begin(),ui.areas.end(),[](auto& h){
        return h.action==Act{Verb::Button,12} && !h.enabled;
    }),"Full health disables personal healing");
    pipView.rest(12);check(preview::restCode==11 && !ui.lock,"Full health keeps the current time");
    player()->critter.health=stat(player(),7)-1;
    pipView.rest(12);check(preview::restCode==16 && !ui.lock,"Heal until fully recovered");
    player()->critter.health=before;
    world::fallout_game_time+=8*864000;
    check(!quests.entries[index].recent(),"Recent filter ages out");
    sharedProgress(vars);
    world::scr_size.offx=1279;world::scr_size.offy=719;
}
}
