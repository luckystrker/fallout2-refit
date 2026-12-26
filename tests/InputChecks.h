// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace scene {
using namespace refit;
void inputChecks(){
    setup();settings.defaults();settings.apply();preview::flags=0;
    preview::prefs.clear();offer.clear();
    check(searchKey("10-мм")==searchKey("10 мм") && searchKey("10мм")==searchKey("10mm") &&
        searchKey("5,56 мм")==searchKey("5.56mm"),"Match spaces, dashes and decimal caliber notation");
    check(searchKey("СТИМУЛЯТОР")==searchKey("стимулятор") && searchKey("ед. 1")!=searchKey("ед. 2"),"Fold case without losing digits");
    int cases=0;
    for(bool en:{false,true}){
        setLocale(en?English:Russian);
        for(auto screen:{Screen::Inventory,Screen::Trade,Screen::Loot}){
            world::target_stack[0]=screen==Screen::Loot?chest:trader;
            beginView(screen);redrawPanel();
            int pane=screen==Screen::Inventory?0:1;
            int expected=screen==Screen::Inventory?2:screen==Screen::Trade?3:1;
            auto& list=bag.list[pane];
            int before=int(bag.list[1-pane].rows.size());
            ui.mx=-1;
            press(DIK_F,true);press(DIK_NUMPAD1);press(DIK_NUMPAD0);press(DIK_SPACE);press(DIK_V);press(DIK_V);
            redrawPanel();
            check(bag.edit==pane && list.query=="10 мм" && int(list.rows.size())==expected,"Find 10mm on the current side");
            check(before==int(bag.list[1-pane].rows.size()) && bag.list[1-pane].query.empty(),"Never filter the other side");
            press(DIK_F,true);press(DIK_TAB);press(DIK_1);press(DIK_0);press(DIK_M);press(DIK_M);
            redrawPanel();
            check(ui.english && list.query=="10mm" && int(list.rows.size())==expected,"Replace the active query and keep focus");
            press(DIK_HOME);press(DIK_RIGHT);press(DIK_DELETE);press(DIK_2);
            check(list.query=="12mm","Insert at caret");
            press(DIK_LEFT,false,true);press(DIK_NUMPAD0);redrawPanel();
            check(list.query=="10mm" && int(list.rows.size())==expected,"Replace selection");
            press(DIK_A,true);press(DIK_W);
            for(int i=0;i<40;++i)press(DIK_W);
            check(list.query.size()==30 && ui.editor.at==30,"Respect query length");
            {TextSize size(150);redrawPanel();if(pane==1)check(ui.editor.first>0,"Long search follows the caret");}
            press(DIK_HOME);redrawPanel();
            check(ui.editor.first==0 && ui.editor.at==0,"Beginning visible after Home");
            press(DIK_BACK,true);redrawPanel();
            check(list.query.empty() && !list.rows.empty() && bag.edit==pane,"Ctrl+Backspace clears only the query");
            press(DIK_ESCAPE);check(bag.edit<0 && !ui.lock,"Escape keeps inventory open");
            ++cases;
        }
    }
    // Search and save-name editing use the same byte limits and selection model.
    TextEntry entry;Str name="123";entry.focus(name,true);
    entry.key(name,{0,DIK_R,0,0,false,true},false,29);
    entry.key(name,{0,DIK_K},false,29);
    check(name=="Кл","New manual save can replace its entire original title");
    for(int i=0;i<40;++i)entry.key(name,{0,DIK_NUMPAD8},true,29);
    check(name.size()==29 && name.back()=='8',"29 bytes for the original engine save name");
    entry.key(name,{0,DIK_HOME},true,29);
    entry.key(name,{0,DIK_RIGHT,0,0,false,true},true,29);
    check(entry.key(name,{0,DIK_A},true,29) && name[0]=='a' && name.size()==29,"Replace at maximum length");
    // Clicking on a thumb with several rows per pixel must not move it.
    ui.downY=32;
    check(trackPosition({0,0,8,100},32,271,6,991,true)==271 &&
        trackPosition({0,0,8,100},32,271,6,991,false)==271,"No track rounding jumps");
    check(cases==6,"Both languages and all three item screens");
    setLocale(AutoLocale);current=nullptr;ui=Panel{};
    // The following field matrix needs assigned slots.
    assign(hero,0,9);assign(hero,2,-5);assign(hero,4,29);assign(hero,6,-7);
}
} // namespace scene
