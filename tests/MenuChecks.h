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
    press(DIK_DOWN);press(DIK_RETURN);
    check(preview::tapped==DIK_S && ui.lock,"Pause to manual save");
    session.reset();ui=Panel{};current=nullptr;
}
}
