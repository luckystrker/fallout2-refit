// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace scene {
using namespace refit;
void menus(){
    beginView(Screen::Title);show("title");
    if(catalogue.resume()){
        choose({Verb::Button,0});
        check(preview::tapped==DIK_L && session.resumeSlot==catalogue.resume()->number,"Continue selects latest entry");
    }
    catalogue.slots.clear();titleView.sent=0;titleView.focus=1;ui.lock=false;
    show("title-empty");titleView.choose(0);check(!ui.lock,"Cannot continue empty archive");
    press(DIK_RETURN);check(ui.lock && preview::tapped==DIK_N,"First start opens native creation");
    beginView(Screen::Pause);show("pause");
    choose({Verb::Button,4});
    check(pauseView.modal() && !pauseView.agree && !ui.lock && ui.reply==-1,"Pause exit opens safely");
    press(DIK_RETURN);
    check(!pauseView.modal() && !ui.lock && !world::game_user_wants_to_quit,"Cancel by default");
    press(DIK_E);press(DIK_DOWN);show("pause-agree");choose({Verb::Cancel});
    check(!pauseView.modal() && !pauseView.agree && ui.reply==-1,"Cancel is always available");
    press(DIK_DOWN);press(DIK_RETURN);
    check(preview::tapped==DIK_S && ui.lock,"Pause to manual save");
    session.reset();ui=Panel{};current=nullptr;
}
}
