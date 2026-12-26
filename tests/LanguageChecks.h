// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace scene {
using namespace refit;
// Exercise the same Win32 INI round trip as the title screen. Never read a
// developer's settings or create one in the test game.
struct TestPreferences {
    TestPreferences(){
        char path[MAX_PATH]{};
        check(GetTempFileNameA(".","rft",0,path)!=0,"Create private preference file");
        preview::prefsFile=path;
    }
    ~TestPreferences(){if(!preview::prefsFile.empty())std::remove(preview::prefsFile.c_str());}
};
void localizedNames(){
    const std::map<int,Str> labels={
        {1,"Leather Armor"},{8,"Spear"},{4,"Knife"},{9,"10mm Pistol"},{40,"Stimpak"},{29,"10mm AP"},
        {41,"Money"},{74,"Brass Knuckles"},{47,"First Aid Kit"},{20,"Frag Grenade"},{6,"Sledgehammer"},
        {14,"Crowbar"},{21,"Plasma Grenade"},{123,"Rock"},{2,"Metal Armor"},{10,"10mm SMG"},{36,"10mm JHP"},
        {18,".44 Magnum"},{15,"Chest"}
    };
    for(auto& l:labels){preview::title[l.first]=l.second;preview::desc[l.first].clear();}
    preview::desc[9]="A simple semiautomatic sidearm with a twelve-round magazine.";
    preview::desc[40]="An injector that restores some Hit Points.";
    preview::desc[4]="A knife with a bone handle.";
    for(auto p:{hero,friend1,trader,chest}){
        for(int i=0;i<p->invenSize;++i){
            auto* obj=p->invenTable[i].object;
            preview::names[obj]=preview::title[obj->protoId];
        }
        for(auto* obj:preview::worn[p])if(obj)preview::names[obj]=preview::title[obj->protoId];
    }
    preview::names[chest]="Chest";preview::names[hero]="Chosen One";
    preview::names[friend1]="Sulik";preview::names[trader]="Maida";
}
void checkTextTables(){
    for(int i=1;i<CommandCount;++i){
        auto& entry=commands[i];
        check(!Str(entry.label()).empty() && !usesCyrillic(entry.label()),"English control "+num(i));
    }
    for(int i=0;i<OptionCount;++i){
        auto& entry=optionDefs[i];
        check(!Str(entry.title()).empty() && !usesCyrillic(entry.title()) &&
              !usesCyrillic(entry.values()) && !usesCyrillic(entry.advice()),"English option "+num(i));
        if(!*entry.values())continue;
        for(int j=0;j<=entry.high-entry.low;++j){
            check(!partName(entry.values.ru,j).empty() && !partName(entry.values.en,j).empty(),"Option choice "+statsPair(i,j));
        }
    }
    for(int n=0;n<fo::SKILL_count;++n)check(!abilityName(n).empty() && !usesCyrillic(abilityName(n)) &&
        !abilityHelp(n).empty() && !usesCyrillic(abilityHelp(n)),"English skill description "+num(n));
    for(int n=0;n<fo::STAT_real_max_stat;++n)if(n!=10)check(!usesCyrillic(statLabels[n]()) && !usesCyrillic(statHelp(n)),
        "English character statistic "+num(n));
}
void languages(){
    setup();profileData();preview::flags=0;
    world::queue=nullptr;hero->tile=20100;friend1->tile=20503;
    world::map_number=54;world::map_elevation=hero->elevation=0;
    settings.defaults();
    for(int i=0;i<fo::SKILL_count;++i){
        preview::messages[{20,100+i}]=skillLabels[i].ru;
        preview::messages[{20,200+i}]=skillHelp[i].ru;
    }
    gameEnglish=detectEnglish();settings.apply();
    check(!uiEnglish && !gameEnglish && Str(categories[1])=="Оружие","Detect Cyrillic regardless of folder");
    beginView(Screen::Title);show("title-language");
    choose({Verb::Language,English});
    check(uiEnglish && Str(titleView.caption(1))=="New Game" && !ui.lock,"Hot switch from title");
    Preferences restart;restart.read();
    check(restart[UiLanguage]==English,"Read back language from a private INI");
    press(DIK_L,true);
    check(!uiEnglish && !ui.lock && Str(categories[1])=="Оружие","Ctrl+L does not load a game");
    press(DIK_L,true);
    check(uiEnglish && Str(categories[1])=="Weapons" && Str(commands[Bag].label())=="Inventory","Late binding");
    preview::englishPass=true;
    show("title");
    checkTextTables();
    check(roundLabel("10mm Armor Piercing",26)=="AP" && roundLabel("10mm Hollow Point",27)=="JHP",
        "Ammo shorthand is independent of UI settings");
    check(noticeColor("Level up!") == amber && noticeColor("You are hit for 3 points of damage.")==red &&
        noticeColor("You are healed.")==green && noticeColor("Вы получили опыт.")==amber,"Both message languages");
    check(service("Gun Shop")==Shop && service("Inn")==Inn && service("Bar")==Pub && service("Barrel")<0,
        "Recognize English signs without matching unrelated props");
    auto& v=settingsView;
    beginView(Screen::Settings);v.collect(Display);show("settings");
    check(v.rows.front()==UiLanguage,"Language at top of interface page");
    press(DIK_LEFT);check(!uiEnglish && v.draft[UiLanguage]==Russian && settings[UiLanguage]==English,"Immediate preview");
    press(DIK_ESCAPE);check(uiEnglish && !v.accepted,"Cancel restores language");
    beginView(Screen::Settings);v.collect(Display);v.resetSection();
    check(!uiEnglish && v.draft[UiLanguage]==AutoLocale,"Default follows language of data");
    v.leave();check(uiEnglish,"Native fallback discards pending changes");
    beginView(Screen::Settings);v.collect(Display);v.nudge(UiLanguage,1);
    press(DIK_RETURN,true);
    restart.read();
    check(v.accepted && !uiEnglish && restart[UiLanguage]==AutoLocale,"Settings apply and persist");
    settings.value[UiLanguage]=English;settings.apply();
    beginView(Screen::Journal);show("pipboy-ru-quests");
    beginView(Screen::Inventory);show("inventory-ru-items");
    check(!ui.english && uiEnglish,"Keyboard follows content");
    press(DIK_F,true);press(DIK_C);press(DIK_N);show("search-ru");
    check(bag.list[0].query=="ст" && bag.edit==0,"Search Cyrillic in English UI");
    press(DIK_TAB);check(ui.english && uiEnglish && bag.list[0].query=="ст","Keep query when changing layout");
    for(int i=0;i<fo::SKILL_count;++i){
        preview::messages[{20,100+i}]=skillLabels[i].en;
        preview::messages[{20,200+i}]=skillHelp[i].en;
    }
    gameEnglish=detectEnglish();
    settings.defaults();settings.apply();
    check(gameEnglish && uiEnglish,"Detect English without OS locale");
    setLocale(Russian);
    check(abilityName(9)=="Взлом" && usesCyrillic(abilityHelp(9)) && Str(commands[Bag].label())=="Инвентарь",
        "Russian interface with English content");
    setLocale(AutoLocale);
    localizedNames();
    world::trait_data[15].name="Gifted";
    check(formatDate(1,8,2241)=="Aug 01 2241","Local date format");
    preview::latinOnly=true;
    beginView(Screen::Inventory);show("inventory");
    press(DIK_F,true);press(DIK_S);press(DIK_T);press(DIK_I);show("find");
    check(ui.english && bag.list[0].query=="sti" && bag.selected().it==med,"Latin inventory search");
    world::target_stack[0]=chest;beginView(Screen::Loot);show("loot");
    world::target_stack[0]=trader;beginView(Screen::Trade);
    check(offer.deposit(0,describe(hero,pistol),1) && offer.deposit(1,describe(trader,trader->invenTable[4].object,6),1),
        "Trade works under English labels");
    show("trade");offer.clear();
    world::inven_dude=nullptr;
    beginView(Screen::Skills);show("skills");
    beginView(Screen::Record);show("character");
    // Text fixtures stand in for an English installation. Nothing in the
    // game directory is changed or redistributed with these examples.
    const char* jobs[]={"Repair the village water pump.","Take a message to the caravan guard.",
        "Find the missing pack animals before nightfall.","Bring a spare radio to the lookout.",
        "Ask the trader about the old road.","Help the doctor collect medical supplies.",
        "Locate the abandoned well.","Search the warehouse for a replacement valve.",
        "Return to the inn and meet the scout.","Find a guide for the canyon.",
        "Escort the mechanic back to town.","Check the tracks north of the gate."};
    int job=0;
    quests.scan(true);
    for(auto& q:quests.entries)if(q.state){
        preview::messages[{8,1500+q.place}]=q.place==0?"Arroyo":q.place==2?"Klamath":"The Den";
        preview::messages[{12,q.textId}]=jobs[job++%12];
    }
    beginView(Screen::Journal);show("pipboy");
    pipView.switchTo(3);show("alarm");
    beginView(Screen::Guide);show("help");
    beginView(Screen::Settings);v.collect(Controls);v.moveFocus(8);show("controls");
    beginView(Screen::Pause);show("pause");
    current=nullptr;ui=Panel{};
    preview::latinOnly=false;
    preview::prefs.clear();game::whichHand=1;
    gunTests();localizedNames();
    hero->critter.health=33;friend1->critter.health=24;preview::stats[hero][7]=47;
    int slots[]={9,0,-5,-2,29,36,-7,0,14,-1};
    for(int i=0;i<10;++i)assign(hero,i,slots[i]);
    // The earlier mixed-language log preserves its original item names.
    logbook={};feed={};session.notice.clear();preview::latinOnly=true;tacticsChecks();
    preview::latinOnly=false;
    preview::englishPass=false;gameEnglish=false;settings.defaults();settings.apply();
}
} // namespace scene
