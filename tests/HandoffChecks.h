// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace scene {
using namespace refit;
// A press, its release, and the outer engine poll can all be on different
// sides of a turn or an original (non-Refit) prompt.
void handoffs(){
    setup();settings.defaults();settings.apply();session.reset();
    world::inven_dude=nullptr;world::map_elevation=0;
    hero->tile=20100;friend1->tile=20302;
    auto shiftTo=[](Obj* actor){
        world::obj_dude=world::combat_turn_obj=actor;
        preview::flags=sfall::COMBAT|sfall::PCOMBAT;
        deck.update(true);
    };
    enterField();
    // Fallout starts a nested combat loop from intface_use_item when the
    // active hand is clicked during exploration. It polls before returning.
    static int started=0;
    started=0;
    preview::onHandUse=[](){
        ++started;
        preview::flags=sfall::COMBAT|sfall::PCOMBAT;
        world::combat_turn_obj=hero;
        deck.update(true);
        check(button(DIK_SPACE) && fieldInput(-1)==32,"End turn inside combat started by clicking a weapon");
        check(tapAt(Dock::Bar,{Verb::Trigger,Bag})=='i',"Click inventory before the weapon call returns");
        world::combat_turn_obj=nullptr;preview::flags=0;
        deck.update(true);
    };
    world::itemButtonItems[activeHand()].mode=1;
    tapAt(Dock::Bar,{Verb::Hand,activeHand()});
    preview::onHandUse=nullptr;
    check(started==1 && !deck.busy && field.queue.empty(),"Release hand once and discard no fresh combat input");
    shiftTo(hero);
    aimAt(Dock::Bar,{Verb::Trigger,Bag});mouse(0,true);
    check(deck.pane.left && deck.pane.capture==Dock::Bar,"Start bag click as player");
    shiftTo(friend1);
    check(captureMouse(),"Keep consuming the old button until release");
    aimAt(Dock::Bar,{Verb::Trigger,Bag});mouse(0,false);
    check(fieldInput(-1)==-1 && deck.pending.empty(),"A companion cannot inherit the previous actor's click");
    frame();check(!captureMouse(),"Release ownership once");
    check(tapAt(Dock::Bar,{Verb::Trigger,Bag})=='i',"A fresh click on the companion's turn works");

    shiftTo(hero);
    check(button(DIK_I),"Queue bag command");
    world::obj_dude=world::combat_turn_obj=friend1;
    check(fieldInput(-1)==-1 && field.queue.empty(),"Owner changes before the next painted frame");
    shiftTo(friend1);
    check(button(DIK_SPACE),"End companion turn");
    shiftTo(hero);
    check(fieldInput(-1)==-1,"No end turn inherited by the hero");
    aimAt(Dock::Bar,{Verb::Trigger,Bag});mouse(0,true);
    preview::flags=sfall::COMBAT;world::combat_turn_obj=friend1;
    deck.update(true);mouse(0,false);
    shiftTo(hero);
    check(fieldInput(-1)==-1,"No click crosses a non-player turn");

    world::combat_turn_obj=nullptr;preview::flags=0;deck.update(true);
    check(button(DIK_I) && button(DIK_F6) && fieldInput(-1)=='i',"Two keys in one poll");
    world::inven_dude=hero;world::i_wid=sourceWindow();pollMode(sfall::INVENTORY);
    check(current==&bagView && field.queue.empty(),"Entering inventory discards leftover field commands");
    game::win_delete(world::i_wid);pollMode(0);
    check(fieldInput(-1)==-1,"A quicksave cannot leak out after closing a screen");
    check(button(DIK_I) && button(DIK_F8) && button(DIK_F8),"Switch to the stock interface and back");
    frame();
    check(fieldInput(-1)==-1,"An old request cannot fire when restoring Refit");
    int modal=sourceWindow();
    check(!button(DIK_I) && !button(DIK_F8) && !deck.off && field.queue.empty(),"Stock prompt sees its own keys");
    frame();check(!deck.live && !button(DIK_TAB),"Do not consume keys with the bar detached");
    game::win_delete(modal);frame();
    check(deck.live && button(DIK_P) && fieldInput(-1)=='p',"Commands resume after the prompt");
    aimAt(Dock::Bar,{Verb::Trigger,Bag});mouse(0,true);
    check(button(DIK_F8) && captureMouse(),"Switching off does not turn a held click into movement");
    mouse(0,false);frame();
    check(!captureMouse() && !deck.live && button(DIK_F8),"Unlatch on release");
    frame();check(deck.live,"Dashboard returns");
    leaveField();
}
}
