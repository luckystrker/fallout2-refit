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
    std::ofstream(folder+"\\sfalldb.sav",std::ios::binary).put(char(1));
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
    fakeSlot(501);saveComplete();
    catalogue.read();check(catalogue.slots.size()==1 && catalogue.slots[0].managed &&
        catalogue.slots[0].run==run && catalogue.slots[0].level==12,"Receipt binds both files to their run");
    check(!catalogue.safe(501,run,Manual,true) && !catalogue.safe(501,run+1,Quick,false) &&
        catalogue.safe(501,run,Quick,false),"Check category and campaign before replacement");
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
    preview::movingHero=false;check(session.canAuto(),"Free field allows a save");
    session.time.sinceSave=67000;
    beforeTravel();
    check(session.activeWrite && session.kind==Automatic && session.writing==502,"Before travel goes through autosave partition");
    fakeSlot(502);saveFailure();saveComplete();catalogue.read();
    check(!catalogue.get(502)->managed,"Failed sfall write cannot grant ownership");
    session.reset();enabled=false;
    // Only the brand new, self-contained fixture tree is eligible for cleanup.
    for(int n:{501,502}){
        std::remove(catalogue.saveFile(n).c_str());std::remove(catalogue.globals(n).c_str());
        std::remove((catalogue.folder(n)+"\\sfalldb.sav").c_str());
        RemoveDirectoryA(catalogue.folder(n).c_str());
    }
    std::remove(catalogue.records.c_str());RemoveDirectoryA(testDir.c_str());
    preview::saveSandbox.clear();catalogue=ArchiveIndex{};savePolicy=SavePolicy{};
}
}
