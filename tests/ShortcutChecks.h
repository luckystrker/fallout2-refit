// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace scene {
using namespace refit;
void hotkeys(){
    preview::loadMsg(20,"skill");
    settings.defaults();settings.apply();
    enabled=true;preview::flags=0;ui=Panel{};
    check(worldInputAllowed(),"Field commands available");
    check(key(DIK_K,true) && key(DIK_K,false) && fieldInput(-1)=='s',"Modern skills key");
    check(key(DIK_S,true) && key(DIK_S,false) && fieldInput(-1)==-1,"S reserved for camera");
    check(!key(DIK_LCONTROL,true) && key(DIK_3,true) && key(DIK_3,false) && !key(DIK_LCONTROL,false),"Modifier ownership");
    check(fieldInput(-1)=='3' && fieldInput(-1)==-1,"One skill event");
    assign(hero,1,40);assign(hero,2,9);assign(hero,3,-6);
    check(shortcut(hero,3).skill==5 && shortcut(hero,2).pid==9,"Item and skill identity");
    assign(friend1,3,-2);
    check(shortcut(friend1,3).skill==1 && shortcut(hero,3).skill==5,"Separate assignments per companion");
    int id=1035;preview::proto[id].item.inventoryFid=(7<<24)|29;preview::proto[id].item.type=fo::ItemType(drug);
    preview::title[id]="Медикамент";assign(hero,5,id);
    check(!shortcut(hero,5).count && shortcut(hero,5).pid==id,"Remember empty slot");
    item(hero,id,29,drug,"Медикамент",1,15,3);
    check(shortcut(hero,5).count==3,"Restocked slot");
    beginView(Screen::Skills);show("skills");
    skillView.drag({Verb::Select,5},{Verb::Shortcut,6},{});
    skillView.drag({Verb::Shortcut,6},{Verb::Shortcut,7},{});
    check(assignment(hero,7)==-6,"Move skill assignment");
    choose({Verb::Select,4});show("first-aid");
    choose({Verb::Confirm});check(preview::tapped==DIK_ESCAPE && skillResult(0)==5 && skillResult(0)==0,"Return choice once");
    ui=Panel{};current=nullptr;
    check(key(DIK_4,true) && key(DIK_4,false) && fieldInput(-1)=='6',"Quick skill uses original selection");
    preview::flags=sfall::DIALOG;
    check(!key(DIK_4,true) && !key(DIK_4,false) && fieldInput(4)==4,"No command in dialogue");
    preview::flags=0;
    beginView(Screen::Skills);
    press(DIK_I);
    check(nextScreenKey==DIK_I && ui.lock,"Skills to inventory");
    nextScreenKey=0;ui=Panel{};current=nullptr;
    check(keys.assign(Bag,Ctrl+DIK_Y)==0,"Reassign in user profile");
    check(key(DIK_I,true) && key(DIK_I,false) && fieldInput(-1)==-1,"Former binding no longer fires");
    key(DIK_LCONTROL,true);key(DIK_Y,true);key(DIK_Y,false);key(DIK_LCONTROL,false);
    check(fieldInput(-1)=='i',"Custom chord to native event");
    enabled=false;settings.apply();field.reset();
}
}
