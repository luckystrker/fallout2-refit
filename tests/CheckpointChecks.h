// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace scene {
using namespace refit;
void fakeSlot(int n){
    Str folder=catalogue.folder(n);
    check(CreateDirectoryA(folder.c_str(),nullptr)!=0,"Fresh test slot");
    std::vector<Byte> data(29923+128);
    std::memcpy(data.data(),"FALLOUT SAVE FILE",17);data[102]=7;data[104]=30;data[105]=8;data[106]=193;
    std::ofstream(catalogue.saveFile(n),std::ios::binary).write((char*)data.data(),data.size());
    std::ofstream gv(catalogue.globals(n),std::ios::binary);
    auto saveWord=[&](int w){gv.write((const char*)&w,4);};
    saveWord(6);
    for(const char* k:{"RftRun03","RftSlot3","RftKind3","RftMark3","RftLvl02","RftPlay3"}){
        gv.write(k,8);saveWord(sfall::GetGlobalVar(k));saveWord(0);
    }
    const char marker[]={char(0xCC),4,5,2};
    std::ofstream(folder+"\\sfalldb.sav",std::ios::binary).write(marker,4);
}
void checkpoints(){
    Schedule a;savePolicy=SavePolicy{};
    a.reset(50,0);a.update(1000,false);a.update(5000,true);
    check(a.play==50000,"Paused time and suspension gap ignored");
    a.request(EndCombat,5200);check(!a.pending,"Debounce on load");
    for(int n=1;n<=900;++n)a.update(5000+n*1000,true);
    check(a.pending==Interval && !a.ready(905000,false) && a.ready(905000,true),"15 minute checkpoint waits for safety");
    a.written();a.visited(2,905100);a.visited(3,905200);check(!a.pending,"Avoid duplicate on map change");
    a.sinceSave=60000;a.visited(4,970000);
    check(!a.ready(971100,true) && a.ready(972300,true),"Allow arrival scripts to finish");
    savePolicy.onArrival=false;check(!a.ready(974000,true),"Independent arrival switch");
    a.request(EndCombat,980000);check(a.ready(982000,true),"Post combat checkpoint");
    a.request(BeforeTravel,983000);check(a.ready(983000,true),"Departing checkpoint");
    auto testDir=".\\vault-test-"+num(SaveSession::unique());
    check(CreateDirectoryA(testDir.c_str(),nullptr)!=0,"Own save sandbox");
    preview::saveSandbox=testDir;enabled=true;
    savePolicy=SavePolicy{};savePolicy.quickLimit=1;
    catalogue.read();world::curr_pc_stat[1]=12;
    session.begin(0);int run=session.run;
    session.time.play=123000;
    check(vaultSave(2)==1 && session.activeWrite && session.writing==501,"Pick first reserved quick slot");
    char value[30];check(customTitle(value) && Str(value)=="Быстрое сохранение","Explicit description");
    fakeSlot(501);
    Str folder=catalogue.folder(501),proto=folder+"\\proto",critters=proto+"\\critters";
    Str ally=critters+"\\ally.pro",map=folder+"\\town.sav";
    check(CreateDirectoryA(proto.c_str(),nullptr) && CreateDirectoryA(critters.c_str(),nullptr),"Nested map fixture");
    std::ofstream(ally,std::ios::binary).write("LOOT",4);
    std::ofstream(map,std::ios::binary).write("TOWN",4);
    saveComplete();
    catalogue.read();check(catalogue.slots.size()==1 && catalogue.slots[0].managed &&
        catalogue.slots[0].run==run && catalogue.slots[0].level==12,"Receipt binds the entire slot tree to its run");
    check(!catalogue.safe(501,run,Manual,true) && !catalogue.safe(501,run+1,Quick,false) &&
        catalogue.safe(501,run,Quick,false),"Check category and campaign before replacement");
    WIN32_FILE_ATTRIBUTE_DATA attrs{};
    check(GetFileAttributesExA(ally.c_str(),GetFileExInfoStandard,&attrs)!=0,"Read old timestamp");
    auto revise=[&](const char* bytes){
        std::ofstream(ally,std::ios::binary).write(bytes,4);
        auto file=CreateFileA(ally.c_str(),FILE_WRITE_ATTRIBUTES,0,nullptr,OPEN_EXISTING,0,nullptr);
        check(file!=INVALID_HANDLE_VALUE && SetFileTime(file,nullptr,nullptr,&attrs.ftLastWriteTime),"Restore timestamp");
        CloseHandle(file);
    };
    revise("GOLD");
    check(fileStamp(ally)==stampOf(attrs.ftLastWriteTime) && !catalogue.safe(501,run,Quick,false),
        "Companion change with identical length and time cannot use cached receipt");
    revise("LOOT");
    check(catalogue.safe(501,run,Quick,false),"Identical slot can be reused");
    Str late=folder+"\\discovered.sav";
    std::ofstream(late,std::ios::binary).put(char(1));
    check(!catalogue.safe(501,run,Quick,false),"A new map protects the slot");
    check(!std::remove(late.c_str()),"Remove test map");
    check(SetFileAttributesA(map.c_str(),FILE_ATTRIBUTE_READONLY) && !catalogue.safe(501,run,Quick,false),
        "Read-only map protects the whole slot");
    check(SetFileAttributesA(map.c_str(),FILE_ATTRIBUTE_NORMAL) && catalogue.safe(501,run,Quick,false),
        "Read access is not a standing authorization to overwrite");
    session.begin(0);catalogue.read();
    check(session.run!=run && catalogue.activeRun==run && catalogue.resume() && catalogue.resume()->number==501,
        "Unsaved new game doesn't steal Continue");
    session.run=run;
    check(vaultLoad(2)==1 && preview::engineLoads==1 && session.run==run && session.time.play==123000,"Quick load restores campaign/time");
    check(!catalogue.safe(1,run,Quick,false) && !catalogue.safe(501,run,Automatic,false),"Wrong slot ranges");
    std::ofstream(catalogue.saveFile(501),std::ios::binary|std::ios::app).put(char(1));
    check(!catalogue.safe(501,run,Quick,false),"Changed file blocked even after initial validation");
    catalogue.read();check(catalogue.get(501)->kind==Legacy && catalogue.next(run,Quick,1)==502,"Foreign record protected");
    preview::saveResult=0;
    check(!vaultSave(2) && !session.activeWrite && !session.writing,"Cancelled native save leaves no claim");
    preview::saveResult=1;
    ui=Panel{};current=nullptr;enabled=true;
    hero->tile=20100;hero->elevation=0;hero->critter.health=21;hero->critter.damageFlags=0;
    world::map_elevation=0;world::map_number=9;world::obj_dude=hero;
    preview::flags=sfall::COMBAT;check(!session.canAuto(),"Never auto while fighting");
    preview::flags=0;preview::movingHero=true;check(!session.canAuto(),"Wait for movement");
    preview::movingHero=false;quickMap.held=true;
    check(!session.canAuto(),"Skip quick map");
    quickMap.held=false;deck.board.tools=true;
    check(!session.canAuto(),"Skip field menu");
    deck.board.tools=false;field.targetSlot=0;
    check(!session.canAuto(),"Wait for target selection");
    field.targetSlot=-1;
    world::mouse_buttons=1;check(!session.canAuto(),"Skip held native mouse");
    world::mouse_buttons=0;world::gmouse_3d_current_mode=3;check(!session.canAuto(),"Skip native use on");
    world::gmouse_3d_current_mode=0;check(session.canAuto(),"Free field allows a save");
    session.time.sinceSave=67000;
    session.time.previousMap=mapNo();
    auto previousWrites=preview::engineWrites;
    session.time.request(Interval,nowMs());session.tick(nowMs());
    session.idle('i');
    check(preview::engineWrites==previousWrites && session.time.pending==Interval,"No save inside a device poll or pending key");
    inFrame=true;session.idle(-1);inFrame=false;
    check(preview::engineWrites==previousWrites,"No save inside a Refit frame");
    fieldInput(-1);
    check(preview::engineWrites==previousWrites+1 && session.writing==502,"Outer idle loop writes once");
    fakeSlot(502);saveComplete();catalogue.read();
    check(catalogue.get(502)->managed && catalogue.get(502)->kind==Automatic,"Idle checkpoint receipt");
    session.time.sinceSave=67000;
    beforeTravel();
    check(session.activeWrite && session.kind==Automatic && session.writing==503,"Before travel goes through autosave partition");
    fakeSlot(503);saveFailure();saveComplete();catalogue.read();
    check(!catalogue.get(503)->managed,"Failed sfall write cannot grant ownership");
    session.reset();enabled=false;
    // Only the brand new, self-contained fixture tree is eligible for cleanup.
    check(std::remove(ally.c_str())==0 && std::remove(map.c_str())==0 && RemoveDirectoryA(critters.c_str()) &&
         RemoveDirectoryA(proto.c_str()),"Remove nested fixture");
    for(int n:{501,502,503}){
        std::remove(catalogue.saveFile(n).c_str());std::remove(catalogue.globals(n).c_str());
        std::remove((catalogue.folder(n)+"\\sfalldb.sav").c_str());
        RemoveDirectoryA(catalogue.folder(n).c_str());
    }
    check(!std::remove(catalogue.records.c_str()) && RemoveDirectoryA(testDir.c_str()),"Leave no test files");
    preview::saveSandbox.clear();catalogue=ArchiveIndex{};savePolicy=SavePolicy{};
}
}
