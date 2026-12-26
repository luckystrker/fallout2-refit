// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace scene {
using namespace refit;
void exportPanel(const char* name,Panel& panel){
    auto& g=panel.surface.raster;
    preview::dump(name,g.px,g.w,g.h);
    for(auto& hit:panel.areas){
        check(hit.box.x>=0 && hit.box.y>=0 && hit.box.right()<=g.w && hit.box.bottom()<=g.h,"Field control fits surface");
    }
}
void dashboards(){
    logbook={};feed={};settings.defaults();settings.apply();
    enabled=true;ui=Panel{};preview::flags=0;
    hero->critter.health=33;hero->critter.poison=3;
    preview::stats[hero][7]=47;preview::stats[hero][13]=14;
    char rows[100][80]={};std::strcpy(rows[99],"\x95" "Сулик входит");std::strcpy(rows[0]," в бой.");
    std::strcpy(rows[1],"\x95" "Крыса получает 3 урона.");
    feed.last=99;feed.ingest(rows[0],80,2);feed.ingest(rows[0],80,2);
    check(logbook.entries.size()==2 && logbook.entries[1].text=="Сулик входит в бой.","Join native message and wrap ring");
    check(logbook.entries[0].tone==red,"Color damage");
    check(noticeColor("Быстрое сохранение игры прошло успешно.")==green &&
          noticeColor("Автосохранение")!=red && noticeColor("Сулик ранен.")==red &&
          noticeColor("Game saved.")==green,"A save receipt is not a wound");
    check(noticeColor("Замок на двери заклинило.")==sand && noticeColor("The lock is jammed.")==sand,
        "A jammed lock is a warning in either language");
    check(noticeColor("У вас не получается исцеление.")==sand && noticeColor("You fail to heal the wound.")==sand &&
        noticeColor("You heal 5 hit points.")==green,"A failed treatment is not successful healing");
    session.notify("Быстрое сохранение",true);
    std::strcpy(rows[2],"\x95" "Быстрое сохранение игры прошло");
    std::strcpy(rows[3],"успешно.");
    feed.ingest(rows[0],80,4);
    check(logbook.entries.size()==3 && logbook.entries.front().text=="Быстрое сохранение",
          "A verified quicksave is announced once");
    session.notice.clear();logbook.entries.pop_front();
    logbook.add("Вы получили 125 очков опыта.",amber);
    logbook.add("Стимулятор восстановил 6 ОЗ.",green);
    logbook.add("Вы видите торговца.");
    field.reset();
    assign(hero,0,9);assign(hero,1,40);assign(hero,2,-5);assign(hero,3,-2);assign(hero,4,29);
    assign(hero,5,36);assign(hero,6,-7);assign(hero,7,0);assign(hero,8,0);assign(hero,9,-1);
    check(roundLabel("10-мм бронебойные",31)=="ББ" && roundLabel("10-мм экспансивные",31)=="ЭКС",
        "Keep the ammunition type when only the suffix fits");
    Canvas critical;critical.reset(27,17,0);
    counter(critical,0,0,4,3,2);
    check(std::count_if(critical.px.begin(),critical.px.end(),[](Byte p){return p>=126 && p<=130;})>=12,
          "Critical health has bright strokes on the mechanical dial");
    Dashboard layout;Panel panel;
    int widths[]={800,960,1120,1280};
    for(int w:widths){
        panel.surface.raster.reset(w,dashboardHeight);
        layout.draw(panel);
        auto name="hud-"+num(w);exportPanel(name.c_str(),panel);
    }
    preview::flags=sfall::COMBAT|sfall::PCOMBAT;world::combat_free_move=2;
    hero->critter.movePoints=7;world::itemButtonItems[1].mode=1;
    handItem(hero,1)->item.charges=4;
    panel.over={Verb::Attack,1,1};layout.draw(panel);
    exportPanel("hud-turn",panel);
    check(layout.reviewCost(panel.over)==5 && layout.reviewCost({Verb::HotSlot,1})==3,"Dashboard AP preview");
    panel.surface.raster.reset(450,184);layout.ammunition(panel,1);exportPanel("ammo",panel);
    panel.surface.raster.reset(442,260);
    panel.areas.clear();logbook.expanded=true;
    layout.monitor.draw(panel,{0,0,442,260});exportPanel("history",panel);
    layout.monitor.scroll(-1);check(logbook.offset==1,"Read previous event");
    logbook.add("Новый текст");check(logbook.offset==2,"Scroll anchor");
    layout.monitor.scroll(5);check(logbook.offset==0,"Return to latest");
    auto savedLog=logbook;
    logbook={};
    for(int i=0;i<5;++i)logbook.add("Retry",green);
    panel.surface.raster.reset(442,100);
    layout.monitor.draw(panel,{0,0,442,100});
    check(layout.monitor.fit==1 && layout.monitor.full==5,"Repeated lines share one compact row");
    logbook.add("Retry",red);
    layout.monitor.draw(panel,{0,0,442,100});
    check(layout.monitor.fit==2,"Same words with a different warning color stay separate");
    layout.monitor.scroll(-1);
    layout.monitor.draw(panel,{0,0,442,100});
    check(layout.monitor.fit>1,"Scrolling can inspect individual events");
    layout.monitor.scroll(1);logbook.expanded=true;
    panel.surface.raster.reset(442,260);
    layout.monitor.draw(panel,{0,0,442,260});
    check(layout.monitor.fit==6 && logbook.entries.size()==6,"Expansion preserves every event");
    logbook=savedLog;
    logbook.expanded=false;session.notify("Автосохранение",true);
    panel.surface.raster.reset(960,dashboardHeight);
    layout.draw(panel);exportPanel("save-lamp",panel);
    check(std::any_of(panel.areas.begin(),panel.areas.end(),[](auto& h){return h.action==Act{Verb::Indicator,7};}),
        "Nonintrusive notification in the monitor");
    session.notice.clear();hero->critter.poison=0;world::combat_free_move=0;preview::flags=0;enabled=false;
}

void enterField(int w=1280,int h=720){
    enabled=true;bypass=false;ui=Panel{};preview::flags=0;
    field.reset();deck.reset();
    world::scr_size.offx=w-1;world::scr_size.offy=h-1;
    world::num_windows=1;game::allowWindows=true;
    world::main_window=game::win_add(0,0,w,h,0,0);
    world::setInt(FO_VAR_display_win)=world::main_window;
    world::interfaceWindow=game::win_add((w-640)/2,h-99,640,99,0,0);
    deck.update(true);
    check(deck.pane.exists(Dock::Bar),"Show field bar");
    check((lookup(world::interfaceWindow)->flags&fo::WinFlags::Hidden)!=0,"Do not stack native bar");
}
void leaveField(){
    deck.leave();
    check(world::num_windows==3 && !(lookup(world::interfaceWindow)->flags&fo::WinFlags::Hidden),"Close every field surface and restore native controls");
    game::win_delete(world::interfaceWindow);game::win_delete(world::main_window);
    world::setInt(FO_VAR_display_win)=-1;
    world::main_window=world::interfaceWindow=0;game::allowWindows=false;enabled=false;
}
void aimAt(Dock dock,Act act){
    auto& p=deck.pane[dock];
    auto spot=std::find_if(p.areas.begin(),p.areas.end(),[&](auto& h){return h.action==act;});
    check(spot!=p.areas.end(),"Field button present");
    if(dock==Dock::Labels){
        preview::mx=spot->box.cx();preview::my=spot->box.cy();deck.pane.updatePoint();return;
    }
    check(p.surface.raster.w && p.surface.raster.h,"Valid widget surface");
    preview::mx=p.surface.rect.x+spot->box.cx()*p.surface.rect.w/p.surface.raster.w;
    preview::my=p.surface.rect.y+spot->box.cy()*p.surface.rect.h/p.surface.raster.h;
    deck.pane.updatePoint();
}
long tapAt(Dock dock,Act act,bool altButton=false){
    aimAt(dock,act);
    mouse(altButton,true);check(captureMouse(),"No click through");
    mouse(altButton,false);check(captureMouse(),"No release through");
    int event=fieldInput(-1);deck.update(true);
    return event;
}
void barActions(){
    enterField();
    preview::mx=402;preview::my=297;
    mouse(0,true);check(!captureMouse(),"No field input grabbed outside a surface");mouse(0,false);
    check(tapAt(Dock::Bar,{Verb::Trigger,Bag})=='i',"Inventory button");
    check(tapAt(Dock::Bar,{Verb::Trigger,Skills})=='s',"Skills button");
    check(deck.pane.box(Dock::Bar).h==99 && deck.pane.box(Dock::Bar).w<screenW(),"Shorter centered instrument cluster");
    check(deck.pane.exists(Dock::Belt) && deck.belt.expanded,"Separate belt");
    auto& belt=deck.belt;
    check(!option(BeltMode) && belt.count==8 && belt.visible[7]==9 &&
        deck.pane[Dock::Belt].areas.size()==9,"Only bound cells have mouse targets in Auto, including key 0");
    check(tapAt(Dock::Belt,{Verb::HotSlot,9})=='1',"An empty gap does not renumber the next mouse shortcut");
    exportPanel("belt",deck.pane[Dock::Belt]);
    tapAt(Dock::Belt,{Verb::BeltLatch});
    check(!deck.belt.expanded && deck.pane.box(Dock::Belt).w==26,"Fold to latch");
    check(key(DIK_3,true) && key(DIK_3,false) && fieldInput(-1)=='5',"Folded slots retain shortcuts");
    check(key(DIK_Q,true) && key(DIK_Q,false) && fieldInput(-1)==-1,"Expand by key");
    deck.update(true);check(belt.expanded && belt.count==8 && !option(BeltMode),"Q restores Auto without changing settings");
    std::array<int,10> oldBindings{};
    for(int i=0;i<10;++i){oldBindings[i]=assignment(hero,i);assign(hero,i,0);}
    deck.update(true);
    check(!belt.expanded && deck.pane[Dock::Belt].areas.size()==1,"Empty Auto leaves only the latch");
    tapAt(Dock::Belt,{Verb::BeltLatch});
    check(belt.count==10 && !option(BeltMode),"Preview an unbound belt");
    assign(hero,6,-5);assign(hero,0,-2);
    deck.update(true);
    check(belt.count==2 && belt.visible[1]==6 && deck.pane.box(Dock::Belt).h==135 &&
        deck.pane[Dock::Belt].areas.size()==3,"A short belt fits two bound skills at native size");
    check(tapAt(Dock::Belt,{Verb::HotSlot,6})=='5',"Compact skill click addresses the physical key");
    aimAt(Dock::Belt,{Verb::HotSlot,0});mouse(0,true);
    aimAt(Dock::Belt,{Verb::HotSlot,6});mouse(0,false);fieldInput(-1);deck.update(true);
    check(assignment(hero,0)==-5 && assignment(hero,6)==-2,"Swap across hidden gaps");
    assign(hero,6,999991);deck.update(true);
    check(belt.count==2 && !shortcut(hero,6).count,"An unavailable item keeps its empty position");
    for(int i=0;i<10;++i)assign(hero,i,oldBindings[i]);
    deck.update(true);
    tapAt(Dock::Bar,{Verb::ShowTools});
    check(deck.pane.exists(Dock::Tools) && !deck.pane.exists(Dock::Belt),"Menu clears the right side");
    exportPanel("hud-menu",deck.pane[Dock::Tools]);
    check(tapAt(Dock::Tools,{Verb::Trigger,Character})=='c' && !deck.board.tools,"Menu to status");
    tapAt(Dock::Bar,{Verb::ShowModes});
    check(deck.pane.exists(Dock::Modes) && !deck.pane.exists(Dock::Belt),"Expanded mode switch");
    exportPanel("hud-modes",deck.pane[Dock::Modes]);
    tapAt(Dock::Modes,{Verb::Attack,2,1});
    check(world::itemButtonItems[1].mode==2 && !deck.board.modesOpen,"Pick aimed mode");
    tapAt(Dock::Bar,{Verb::LogSize});
    check(deck.pane.exists(Dock::Log),"Expanded log");
    aimAt(Dock::Log,{Verb::History});check(wheel(120) && logbook.offset==1,"Wheel scroll");
    check(key(DIK_ESCAPE,true) && key(DIK_ESCAPE,false) && !deck.pane.exists(Dock::Log),"Escape collapses history");
    tapAt(Dock::Bar,{Verb::Magazine,1});
    check(deck.pane.exists(Dock::Ammo),"Ammo tray shown");
    int oldAmount=handItem(hero,1)->item.charges,other=roundsOf(hero,36);
    preview::flags=sfall::COMBAT|sfall::PCOMBAT;
    hero->critter.movePoints=6;deck.update(true);
    check(!deck.pane.exists(Dock::Ammo),"New combat closes an old ammo request");
    tapAt(Dock::Bar,{Verb::Magazine,1});
    tapAt(Dock::Ammo,{Verb::Rounds,36,1});
    check(!deck.pane.exists(Dock::Ammo) && ap()==4 && handItem(hero,1)->item.ammoPid==36 &&
        oldAmount>0 && handItem(hero,1)->item.charges==other,"Explicit swap replaces magazine and spends one reload");
    tapAt(Dock::Bar,{Verb::Hand,0});check(activeHand()==0,"Switch to left hand");
    tapAt(Dock::Bar,{Verb::Hand,1});check(activeHand()==1,"Switch to right hand");
    settings.value[BeltMode]=1;deck.update(true);
    check(deck.belt.count==10 && deck.pane[Dock::Belt].areas.size()==11,"All 10 shows unassigned drop targets too");
    aimAt(Dock::Belt,{Verb::HotSlot,1});mouse(0,true);
    aimAt(Dock::Belt,{Verb::HotSlot,8});mouse(0,false);fieldInput(-1);deck.update(true);
    check(assignment(hero,8)==40 && !assignment(hero,1),"Move slot without using it");
    settings.value[BeltMode]=0;deck.update(true);
    tapAt(Dock::Belt,{Verb::HotSlot,8},true);
    check(field.targetSlot==8 && key(DIK_ESCAPE,true) && key(DIK_ESCAPE,false) && field.targetSlot==-1,"Begin and cancel target selection");
    tapAt(Dock::Belt,{Verb::HotSlot,8},true);
    check(field.targetSlot==8 && deck.command(Command(Slot1+2))=='5' && field.targetSlot==-1,"A new shortcut ends portrait targeting");
    preview::movingHero=true;
    auto lines=logbook.entries.size();
    auto stockBefore=quantityOf(hero,40);
    tapAt(Dock::Belt,{Verb::HotSlot,8});
    check(quantityOf(hero,40)==stockBefore && logbook.entries.size()==lines+1 &&
          logbook.entries.front().tone==amber,"A click on a busy actor is explained just like a shortcut");
    preview::movingHero=false;
    check(key(DIK_F8,true) && key(DIK_F8,false) && deck.off && !deck.live,"Native field fallback");
    check(!key(DIK_I,true) && !key(DIK_I,false),"Release native keys to the game");
    Obj* participants[]={hero,friend1};
    world::combat_list=participants;world::list_total=world::list_com=2;
    key(DIK_F8,true);key(DIK_F8,false);deck.update(true);
    check(deck.live && !deck.off && world::num_windows==7 && deck.pane.exists(Dock::Crew) &&
        deck.pane.exists(Dock::Turns) && deck.pane.exists(Dock::Bar),"Resume once");
    world::combat_list=nullptr;world::list_total=world::list_com=0;
    preview::flags=0;
    leaveField();
}
}
