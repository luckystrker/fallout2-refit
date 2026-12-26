// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace scene {
using namespace refit;
void onTarget(){
    setup();settings.defaults();settings.apply();
    world::num_windows=1;game::allowWindows=true;
    world::curr_stack=0;world::game_user_wants_to_quit=0;
    enabled=true;preview::flags=sfall::INTFACEUSE|sfall::COMBAT|sfall::PCOMBAT;
    world::i_wid=game::win_add(0,0,300,300,black,fo::WinFlags::Exclusive);
    auto& u=useOn;u.armed=true;u.subject=friend1;
    check(u.available() && mode()==Screen::UseOn,"Targeted use separated from inventory");
    beginView(Screen::UseOn);show("use-backpack");
    press(DIK_F,true);press(DIK_C);press(DIK_N);press(DIK_B);show("use-find");
    check(bag.selected().it==med && u.editing(),"Search for targeted use");
    press(DIK_RETURN);check(!u.pending.it && !u.editing(),"Finish typing without using the item");
    hero->critter.movePoints=1;press(DIK_RETURN);
    check(!u.pending.it && !ui.status.empty(),"Insufficient AP");
    hero->critter.movePoints=4;ui.status.clear();
    choose({Verb::Select,0},true);check(u.pending.it==med,"Confirm result rather than unsorted slot");
    preview::usedKey=nullptr;
    int id=med->id;med->id=123456;
    check(u.deliver(friend1)==-1 && !preview::usedKey,"Recheck object after a script changes the list");med->id=id;
    press(DIK_RETURN);preview::actionResult=-1;
    check(u.deliver(friend1)==27 && hero->critter.movePoints==4,"Failed use is free");
    u.armed=true;preview::actionResult=0;preview::usedKey=nullptr;
    press(DIK_RETURN);check(u.deliver(friend1)==27 && hero->critter.movePoints==2 && preview::usedKey==med,"One successful use charges 2 AP");
    u.armed=true;preview::flags=sfall::INTFACEUSE;ui.status.clear();
    auto* box=item(hero,531,17,container,"Сумка",1,1);
    item(box,665,30,keyItem,"Латунный ключ",0,1);
    beginView(Screen::UseOn,800,480);press(DIK_END);show("use-small");press(DIK_RETURN);
    check(!u.pending.it && bag.list[0].path.size()==1,"Browse subcontainers");
    show("use-nested");press(DIK_ESCAPE);check(bag.list[0].path.empty() && !ui.lock,"Return to parent");
    press(DIK_ESCAPE);check(u.quit && u.deliver(friend1)==27,"Cancel without applying");
    u.leave();game::win_delete(world::i_wid);u=UseOn{};
    ui=Panel{};current=nullptr;game::allowWindows=false;enabled=false;preview::flags=0;
}
}
