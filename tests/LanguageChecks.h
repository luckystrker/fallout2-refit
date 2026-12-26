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
    check(perkTitle(-1).empty() && perkHelp(fo::PERK_count).empty() && killTitle(-1).empty() &&
        killHelp(fo::KILL_TYPE_count).empty(),"Bounds for character labels");
    for(int n=0;n<fo::PERK_count;++n){
        check(!perkTitle(n).empty() && !usesCyrillic(perkTitle(n)) && !perkHelp(n).empty() &&
              !usesCyrillic(perkHelp(n)),"English award on Cyrillic data "+num(n));
    }
    for(int n=0;n<fo::KILL_TYPE_count;++n)check(!killTitle(n).empty() && !usesCyrillic(killTitle(n)) &&
        !killHelp(n).empty() && !usesCyrillic(killHelp(n)),"English kill counter "+num(n));
    auto modded=world::perk_data[0];modded.name="Другая награда";modded.description="Правила сценария";
    sfall::customAward=&modded;
    check(perkTitle(0)==modded.name && perkHelp(0)==modded.description,"Keep sfall award overrides intact");
    sfall::customAward=nullptr;
    for(int n=0;n<fo::TRAIT_count;++n)check(!traitTitle(n).empty() && !usesCyrillic(traitTitle(n)) &&
        !traitHelp(n).empty() && !usesCyrillic(traitHelp(n)) && !usesCyrillic(startingTraits[n].area()),
        "English trait card "+num(n));
    for(int n=0;n<fo::SKILL_count;++n)check(!abilityName(n).empty() && !usesCyrillic(abilityName(n)) &&
        !abilityHelp(n).empty() && !usesCyrillic(abilityHelp(n)),"English skill description "+num(n));
    for(int n=0;n<fo::STAT_real_max_stat;++n)if(n!=10)check(!usesCyrillic(statLabels[n]()) && !usesCyrillic(statHelp(n)),
        "English character statistic "+num(n));
}
// Re-use the same scene composition and layout when toggling the review
// between languages. Original input and fixture assertions still run first.
void matchedScreens(){
    auto& v=settingsView;
    beginView(Screen::Guide);show("help");
    guide.section(GuideView::Objects);show("help-items");
    press(DIK_9);show("help-text");
    check(guide.topic==GuideView::TextAndLog,"Help for input and journal");
    press(DIK_END);show("help-journal");
    check(guide.offset+guide.rows>=int(guide.entries.size()) && guide.entries.back().key.find("F /")==0,
        "Read the last journal shortcut without requiring a second page");
    check(chordName(DIK_NUMPAD7+Ctrl)=="Ctrl+Num 7" && scanName(DIK_DELETE)=="Del","Physical key labels");
    beginView(Screen::Settings);v.collect(Controls);v.moveFocus(8);show("controls");
    v.collect(Display);show("display");
    v.collect(Saves);show("save-settings");
    beginView(Screen::Pause);show("pause");press(DIK_E);show("pause-exit");press(DIK_N);
    world::inven_dude=hero;
    beginView(Screen::Inventory);show("pack");
    bag.twoBags=true;bag.rebuild();show("packs");
    beginView(Screen::Inventory,960,540);
    preview::desc[moneyPid]=tr("Монеты принимают в магазинах Пустоши.","Merchants across the wasteland accept these coins.");
    bag.drawer=true;bag.rebuild();
    auto& pack=bag.list[0].rows;
    auto money=std::find_if(pack.begin(),pack.end(),[](const Row& row){return row.pid==moneyPid;});
    check(money!=pack.end() && money->qty>=23,"Transferable cash in the language fixture");
    bag.list[0].select(int(money-pack.begin()));show("wallet");
    check(bag.compact() && bag.outgoing()==friend1 && bag.selected().pid==moneyPid,"Recipient in compact cash card");
    choose({Verb::Quantity});press(DIK_2);press(DIK_3);show("wallet-amount");press(DIK_ESCAPE);
    check(!bag.quantity && bag.selected().qty==387,"No transfer on cancel in either language");
    world::target_stack[0]=chest;beginView(Screen::Loot);show("chest");
    check(multipleOwners() && lootAvailable(),"Both adventurers can loot a chest");
    choose({Verb::Select,1,1});show("chest-recipient");
    choose({Verb::Owner});show("chest-owners");press(DIK_ESCAPE);
    beginView(Screen::Loot,960,540);bag.focus=0;show("small-loot");
    check(bag.compact() && transferTarget()==chest && takeHint().find(nameOf(hero))!=Str::npos,
        "Take all targets the pack, even while a left row would move to the chest");
    choose({Verb::Source,1});show("small-recipient");
    check(bag.who()==friend1 && takeRecipient().find(nameOf(friend1))!=Str::npos &&
        takeRecipient().find(num(spare(friend1)))!=Str::npos,"Recipient plate follows the party switch");
    choose({Verb::Owner});show("small-pick");check(offer.capacity,"Tap the plate to pick a recipient");press(DIK_ESCAPE);
    world::target_stack[0]=friend1;world::dialog_target_is_party=1;
    beginView(Screen::Trade);show("party-exchange");
    check(!trading() && !multipleOwners() && std::none_of(ui.areas.begin(),ui.areas.end(),[](auto& a){
        return a.action.v==Verb::Owner || a.action.v==Verb::Source || a.action.v==Verb::PassTo;
    }),"No redundant character controls when exchanging with the only companion");
    for(int side=0;side<2;++side){
        bag.focus=side;
        auto* recipient=side?hero:friend1;
        check(transferTarget()==recipient && transferSummary(false).find(nameOf(recipient))!=Str::npos &&
            transferSummary(true).find(nameOf(recipient))!=Str::npos,"Show the actual destination for both sides");
    }
    setBagOwner(1);check(bag.who()==hero,"Do not put the companion on both sides");
    world::dialog_target_is_party=0;
    world::target_stack[0]=trader;beginView(Screen::Trade);
    check(offer.deposit(0,describe(hero,pistol),1) && offer.deposit(1,describe(trader,trader->invenTable[4].object,6),1),
        "Preview each offer in both languages");
    show("barter");bag.drawer=true;bag.tradeCard=true;show("comparison");offer.clear();
    world::inven_dude=nullptr;
    world::pc_trait[1]=fo::TRAIT_fast_shot;
    beginView(Screen::Record);show("sheet");
    choose({Verb::Group,PlayerFile::Talents});show("traits");
    check(recordView.picked()->facts.size()==8 && recordView.picked()->title==traitTitle(fo::TRAIT_gifted),
        "Localized trait identifies its contributions");
    choose({Verb::Select,1});show("fast-shot");
    check(recordView.picked()->title==traitTitle(fo::TRAIT_fast_shot) && !recordView.picked()->explanation.empty(),
        "Trait with no numeric stat adjustment");
    choose({Verb::Select,2});show("awards");
    check(recordView.picked()->title==perkTitle(0) && recordView.picked()->explanation==perkHelp(0),
        "Character award uses the visible UI language");
    choose({Verb::Select,3});show("gain-str");
    check(recordView.picked()->title==perkTitle(84) && !recordView.picked()->facts.empty(),
        "The stat breakdown uses the same award name as the perk card");
    choose({Verb::Group,PlayerFile::Kills});show("counters");
    check(recordView.picked()->title==killTitle(7) && recordView.picked()->amount=="12",
        "Translated counter retains the same total");
    auto& stats=recordView.picked()->facts;
    check(stats.size()==2 && stats[0].number=="22" && stats[1].number=="55%","One total across categories");
    world::pc_trait[1]=-1;
    beginView(Screen::Journal);show("quests");pipView.switchTo(3);show("alarm");
    if(!townForChecks.objects.empty()){
        auto original=world::map_number;
        world::map_number=townForChecks.level/3;
        if(gameEnglish)preview::messages[{8,200+mapNo()*3+floorNo()}]="Downtown";
        beginView(Screen::Area);localView.scene=townForChecks;localView.full=true;show("town");
        world::map_number=original;
    }
    int slots[]={9,0,-5,-2,29,36,-7,0,14,-1};
    for(int n=0;n<10;++n)assign(hero,n,slots[n]);
    beginView(Screen::Guide);guide.section(GuideView::BeltKeys);show("help-slots");
    check(guide.entries.at(4).content==skillTitle(4) && guide.entries.at(4).skill==4 &&
        guide.entries.at(3).content.empty() && guide.entries.at(2).icon>0 && guide.entries.at(11).skill==0 &&
        guide.rows>=int(guide.entries.size()),"Show every slot with real skill names and inventory icons");
    beginView(Screen::Skills);show("abilities");
    current=nullptr;ui=Panel{};
}
void matchedField(bool en){
    current=nullptr;ui=Panel{};preview::latinOnly=false;
    preview::englishPass=gameEnglish=en;settings.defaults();settings.apply();
    preview::prefs.clear();game::whichHand=1;
    setup();gunTests();
    friend1->protoId=static_cast<fo::ProtoID>(16777313);
    friend1->artFid=preview::proto[friend1->protoId].fid;
    if(en)localizedNames();
    hero->critter.health=33;friend1->critter.health=24;preview::stats[hero][7]=47;
    int slots[]={9,0,-5,-2,29,36,-7,0,14,-1};
    for(int i=0;i<10;++i)assign(hero,i,slots[i]);
    // Clear the earlier test events. Names in existing history stay in the
    // original language even when the player changes UI preferences.
    logbook={};feed={};session.notice.clear();preview::latinOnly=en;
    tacticsChecks();
    preview::disposition=2;showGrowth=false;
    enterField();
    tapAt(Dock::Crew,{Verb::Portrait,friend1->id},true);exportPanel("sulik",deck.pane[Dock::Member]);
    tapAt(Dock::Member,{Verb::Details,2});exportPanel("behavior",deck.pane[Dock::Member]);
    tapAt(Dock::Member,{Verb::Cancel});tapAt(Dock::Crew,{Verb::TeamMenu});
    exportPanel("orders",deck.pane[Dock::Orders]);
    leaveField();
    preview::latinOnly=false;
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
    matchedScreens();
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
    world::inven_dude=hero;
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
    for(int n=0;n<fo::PERK_count;++n){
        auto old=world::perk_data[n];
        world::perk_data[n].name=perkCaptions[n].name.en;
        world::perk_data[n].description=perkCaptions[n].help.en;
        check(usesCyrillic(perkTitle(n)) && usesCyrillic(perkHelp(n)),"Russian perk on English data "+num(n));
        world::perk_data[n]=old;
    }
    for(int n=0;n<fo::KILL_TYPE_count;++n)check(usesCyrillic(killLabels[n]()) &&
        usesCyrillic(killHelp(n)),"Russian kill counter "+num(n));
    for(int n=0;n<fo::TRAIT_count;++n){
        auto old=world::trait_data[n];
        world::trait_data[n].name=startingTraits[n].name.en;
        world::trait_data[n].description=startingTraits[n].description.en;
        check(usesCyrillic(traitTitle(n)) && usesCyrillic(traitHelp(n)) && usesCyrillic(startingTraits[n].area()),
            "Russian trait on English data "+num(n));
        world::trait_data[n]=old;
    }
    check(abilityName(9)=="Взлом" && usesCyrillic(abilityHelp(9)) && Str(commands[Bag].label())=="Инвентарь",
        "Russian interface with English content");
    setLocale(AutoLocale);
    localizedNames();
    world::trait_data[15].name="Gifted";
    // Keep the installed perk and kill data intact even in the English pass.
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
    matchedScreens();
    aimed();dialogue();records();worldMap();
    matchedField(false);matchedField(true);
    preview::englishPass=false;gameEnglish=false;settings.defaults();settings.apply();
}
} // namespace scene
