// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace scene {
using namespace refit;
SaveInfo dummyRecord(int n,int run,int type,Stamp stamp,const SaveInfo& src){
    auto s=src;s.number=n;s.run=run;s.kind=type;s.managed=true;s.stamp=stamp;s.nonce=n;s.level=7;s.seconds=9285;
    s.comment=tr("Рынок после боя","Market after the fight");
    s.location=tr("Кламат","Klamath");s.name=tr("Стрелок","Gunslinger");return s;
}
void records(){
    catalogue.read();
    SaveInfo old;
    if(auto* s=catalogue.get(1)){old=*s;check(s->thumb.data.size()==224*133 && s->thumb.width==224,"Complete game thumbnail");}
    else {
        old.number=1;old.kind=Legacy;old.name="Странник";old.comment="Пустошь";
        old.stamp=134036832000000000ull;old.location="Кламат";
    }
    old.comment=tr("Первая стоянка","First camp");
    old.name=tr("Странник","Wanderer");
    old.location=tr("Кламат","Klamath");
    auto& v=saveView;
    int run=66;
    catalogue.slots.clear();catalogue.activeLegacy=catalogue.activeRun=0;
    v.prepare(false,0);beginView(Screen::Saves);show("load-empty");
    press(DIK_TAB);press(DIK_DOWN);press(DIK_RETURN);
    check(v.items.empty() && v.runs.empty() && v.tab==AllKinds && !v.finished && !v.number(),
          "An empty install has no phantom campaign, legacy filter or keyboard load");
    v.prepare(false,run);beginView(Screen::Saves,800,600);show("load-first");
    check(v.runs.empty() && v.items.empty() && v.tab==AllKinds,"An unsaved game is not a save group");
    catalogue.slots.push_back(old);
    v.prepare(false,0);beginView(Screen::Saves,800,600);show("load-single");
    check(v.tab==Legacy && v.number()==1 && std::none_of(ui.areas.begin(),ui.areas.end(),[](const auto& h){
        auto id=h.action.v;return id==Verb::Group || id==Verb::Source || id==Verb::Prev || id==Verb::Next;
    }),"No empty page arrows or categories under the only old save");
    for(int i=2;i<=9;++i){auto slot=old;slot.number=i;catalogue.slots.push_back(slot);}
    catalogue.activeRun=77;catalogue.activeLegacy=9;
    v.prepare(false,77);beginView(Screen::Saves);show("load-old");
    check(v.tab==Legacy && v.number()==9 && v.first==2 && v.runs.empty(),"F5 points to the opened legacy save, even past page one");
    press(DIK_TAB);press(DIK_LEFT);
    check(v.tab==Legacy && v.number()==9,"Do not tab into a missing playthrough");
    catalogue.slots.push_back(dummyRecord(501,run,Quick,old.stamp+1,old));
    v.prepare(false,77);
    check(v.tab==Legacy && v.number()==9 && v.runs.size()==1,"Opening an old save keeps the legacy selection with other campaigns present");
    v.cycle(1);
    check(v.number()==501 && v.tab==AllKinds,"Switch to an existing playthrough from the legacy list");
    v.tab=Manual;v.collect();beginView(Screen::Saves);show("load-filter-empty");
    press(DIK_RETURN);
    check(!v.finished && v.items.empty(),"An empty category never loads a different save");
    catalogue.activeLegacy=0;
    check(old.kind==Legacy && !old.canReplace(run,Manual),"Older slots are read-only");
    auto t=old.stamp;
    catalogue.slots={old};catalogue.occupied.fill(false);catalogue.occupied[1]=true;
    for(int i=0;i<5;++i){
        catalogue.slots.push_back(dummyRecord(501+i,run,Quick,t+50-i,old));
        catalogue.slots.push_back(dummyRecord(511+i,run,Automatic,t+30-i,old));
        catalogue.occupied[501+i]=catalogue.occupied[511+i]=true;
    }
    catalogue.slots.push_back(dummyRecord(2,run,Manual,t+28,old));
    catalogue.slots.push_back(dummyRecord(503+20,15,Quick,t+90,old));
    catalogue.occupied[2]=true;catalogue.occupied[523]=true;
    std::sort(catalogue.slots.begin(),catalogue.slots.end(),ArchiveIndex::earlier);
    catalogue.activeRun=run;
    check(catalogue.resume()->number==501,"Resume last campaign, not latest unrelated save");
    check(catalogue.next(run,Manual)==3,"Free manual slot");
    check(catalogue.next(run,Quick,5)==505 && catalogue.next(run,Automatic,5)==515,"Oldest in class");
    check(catalogue.next(run,Automatic,6)==506,"First free managed slot");
    check(catalogue.next(78,Quick,1)==506,"Never overwrite other playthroughs");
    v.prepare(false,run);beginView(Screen::Saves);show("load");
    choose({Verb::Group,Legacy});show("legacy");
    check(v.number()==1 && v.items.size()==1,"Legacy category");
    choose({Verb::Select,0},true);check(v.finished && v.choice==1,"Load legacy");
    v.prepare(true,run);beginView(Screen::Saves,800,600);show("save");
    check(v.items.size()==2 && !v.number(),"Only manual plus new");
    choose({Verb::Select,1},true);show("save-name");
    press(DIK_RETURN);show("save-confirm");check(v.stage==2 && !v.finished,"Explicit overwrite confirmation");
    press(DIK_ESCAPE);press(DIK_ESCAPE);check(!v.stage && !v.finished,"Cancel changes without writing");
    press(DIK_HOME);press(DIK_RETURN);press(DIK_R);press(DIK_K);press(DIK_RETURN);
    check(v.finished && v.description==(gameEnglish?"rk":"кл") && v.choice==3,"Save in the current input layout");
    v=SaveView{};
}
}
