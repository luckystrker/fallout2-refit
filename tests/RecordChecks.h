// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace scene {
using namespace refit;
void profileData(){
    preview::loadMsg(20,"skill");preview::loadMsg(50,"stat");preview::loadMsg(51,"perk");preview::loadMsg(52,"trait");
    auto phrase=[](int file,int id){return preview::messages[{file,id}].c_str();};
    for(int n=0;n<fo::STAT_real_max_stat;++n){
        auto& s=world::stat_data[n];
        s.name=phrase(50,100+n);s.description=phrase(50,200+n);
        s.image=n==7?10:n==9?18:n;
    }
    for(int n=0;n<fo::SKILL_count;++n){
        auto& s=world::skill_data[n];
        s.image=28+n;s.statA=5;s.statB=-1;s.skillPointMulti=1;s.statMulti=4;
    }
    world::skill_data[0].base=5;
    for(int n=0;n<fo::TRAIT_count;++n){
        auto& t=world::trait_data[n];t.name=phrase(52,100+n);t.description=phrase(52,200+n);t.image=55+n;
    }
    world::pc_trait[0]=15;world::pc_trait[1]=-1;
    for(int n=0;n<fo::PERK_count;++n){
        auto& s=world::perk_data[n];s.name=phrase(51,101+n);s.description=phrase(51,1101+n);s.image=72+n;s.stat=-1;
    }
    preview::ranks[0]=1;preview::ranks[84]=1;
    world::obj_dude=hero;
    world::inven_dude=nullptr;
    world::partyMemberList[0].object=hero;world::partyMemberCount=2;
    auto& stats=preview::stats[hero];
    stats={7,7,5,4,8,8,6,42,9,15,0,3,185,14,2,6,0};
    stats[33]=21;hero->critter.health=32;
    for(int n=0;n<35;++n)preview::rawStat[n]=stats[n]-(n<7)-(n==0);
    preview::rawStat[9]=5;preview::statMods[9]=10;
    preview::skillValue[0]=65;
    world::curr_pc_stat[0]=17;world::curr_pc_stat[1]=2;world::curr_pc_stat[2]=1520;
    auto* vest=item(nullptr,2,1,armor,"Металлическая броня",35,1200);
    preview::worn[hero][0]=vest;
    auto& armorData=preview::proto[2].item.armor;
    armorData.armorClass=10;armorData.perk=-1;
    armorData.damageResistance[0]=20;armorData.damageThreshold[0]=2;
    stats[24]=preview::statMods[24]=20;stats[17]=preview::statMods[17]=2;
    preview::title[87]="Препарат";preview::desc[87]="Временный эффект.";
    hero->critter.damageFlags=0;hero->critter.poison=8;hero->critter.rads=12;
    preview::names[hero]="Избранный";
}
void record(){
    using Tab=PlayerFile;
    settings.defaults();settings.apply();profileData();
    enabled=true;preview::flags=sfall::CHARSCREEN;
    game::allowWindows=true;world::num_windows=1;
    int win=game::win_add(0,0,640,480,black,fo::WinFlags::Exclusive);
    world::setInt(0x5709D0)=1;
    check(!sheetAllowed(),"Creation must remain vanilla");
    world::setInt(0x5709D0)=0;
    check(sheetAllowed(),"In-game character sheet");
    auto& v=recordView;
    v.armed=true;v.original=win;
    check(v.available() && mode()==Screen::Record,"Character sheet after level-up");
    fo::QueueDrugData changes{};changes.pid=87;changes.stat0=fo::STAT_st;changes.amount0=-1;
    fo::Queue q={world::fallout_game_time+12000,fo::drug_effect_event,hero,reinterpret_cast<DWORD*>(&changes),nullptr};
    world::queue=&q;
    beginView(Screen::Record);show("character");
    auto& f=v.file;
    check(f.groups[Tab::SkillsList].size()==18 && f.groups[Tab::StatsList].size()==25,"Skills and derived stats");
    check(f.special[0].facts.size()==3 && f.special[0].sum==7,"Base, trait and stat perk named");
    check(f.groups[Tab::SkillsList][0].facts.size()==5 && f.groups[Tab::SkillsList][0].sum==65,"Tag, trait and SPECIAL contribution");
    check(f.groups[Tab::SkillsList][0].facts.at(2).number=="+9","Training uses the character's invested skill points");
    auto untrained=f.ability(1);
    check(std::none_of(untrained.facts.begin(),untrained.facts.end(),[](auto& t){
        return t.text==tr("Получено за обучение","From training");
    }),"Untrained skills have no fictitious penalty");
    check(f.groups[Tab::Effects].size()==4,"Radiation, poison, armor and pending drug");
    check(f.groups[Tab::Effects].back().facts.size()==2,"Effect time and one real stat");
    check(f.groups[Tab::Talents].size()>=4,"Trait, perks and sfall extended entry");
    check(f.groups[Tab::Talents].front().facts.size()==8,"Trait lists affected stats and folds identical skill modifiers");
    world::pc_trait[1]=1;world::trait_data[1].name="Громила";
    CharacterCard both;
    SourceFacts::traits(both,hero,0,3,false);
    check(both.facts.size()==2 && both.facts[1].number=="+2","Split compatible trait modifiers");
    CharacterCard modded;
    SourceFacts::traits(modded,hero,0,4,false);
    check(modded.facts.size()==1 && modded.facts[0].number=="+4","Modified rules retain the engine total");
    world::pc_trait[1]=-1;
    check(!v.canTrain(0,false),"Cannot refund previously earned points");
    choose({Verb::Plus});check(sheetCommand()=='+' && world::getInt(0x51852C)==0 && world::getInt(0x5707D0)==61,"Return adjustment to native editor");
    check(world::curr_pc_stat[0]==17 && preview::skillValue[0]==65,"UI never modifies points");
    preview::skillValue[0]+=2;--world::curr_pc_stat[0];v.reload();show("skill-point");
    check(v.canTrain(0,false) && v.file.points==16,"Read new cost and slider state");
    press(DIK_TAB);check(!ui.lock && v.changed && !ui.status.empty(),"Do not lose edited skills when switching to map");ui.status.clear();
    choose({Verb::Minus});check(sheetCommand()=='-',"Native refund");
    choose({Verb::Display,0});show("special");
    choose({Verb::Group,Tab::StatsList});show("derived");
    choose({Verb::Select,2});show("armor-sources");
    check(v.picked()->facts[1].text=="Металлическая броня","Worn armor identified");
    choose({Verb::Group,Tab::Effects});show("effects");
    choose({Verb::Select,3});show("drug");
    choose({Verb::Group,Tab::Talents});show("perks");
    choose({Verb::Group,Tab::Fame});show("reputation");
    choose({Verb::Group,Tab::Kills});show("kills");
    check(v.picked()->amount=="12","Sort kill counts");
    settings.value[FontScale]=4;settings.apply();
    beginView(Screen::Record,800,480);show("character-small");
    press(DIK_NEXT);check(v.selected>0 && v.top>0,"Page skills");
    press(DIK_TAB,true);check(v.tab==Tab::StatsList,"Category keys");
    preview::portraitXP=6000;v.reload();check(v.file.nextLevel==6000,"Custom XP table");
    hero->critter.damageFlags=fo::DAM_BLIND;
    preview::stats[hero][1]=2;v.reload();
    check(v.file.special[1].sum==2 && v.file.special[1].facts.back().number=="-5","Current injury");
    hero->critter.damageFlags=0;
    press(DIK_ESCAPE);check(v.command==502,"Cancel via native editor");ui.lock=false;v.command=-1;
    press(DIK_RETURN);check(v.command==500,"Commit via native editor");
    world::queue=nullptr;preview::portraitXP=0;
    current=nullptr;ui=Panel{};v=RecordView{};game::win_delete(win);
    game::allowWindows=false;enabled=false;preview::flags=0;settings.defaults();settings.apply();
}
}
