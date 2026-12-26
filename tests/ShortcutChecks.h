// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace scene {
using namespace refit;
void hotkeys(){
    setup(); // Keep inventory cases independent of earlier barter tests.
    preview::loadMsg(20,"skill");
    Canvas icons;icons.reset(536,146);
    icons.metal({0,0,536,146});
    for(int i=0;i<8;++i){
        int x=8+i*65;
        icons.slit({x,6,64,69});
        icons.patch(skillEmblem(i),{0,0,32,32},{x,8,64,64},true);
        HotItem skill;skill.skill=i;
        drawSlot(icons,{x,80,64,56},skill,i,false,false);
        auto& px=skillEmblem(i).data;
        check(std::count_if(px.begin(),px.end(),[](Byte v){return v && v<229;})>138,"Visible skill pixels");
        for(int j=0;j<i;++j)check(px!=skillEmblem(j).data,"Distinct skill relief");
    }
    preview::dump("emblems",icons.px,icons.w,icons.h);
    settings.defaults();settings.apply();
    enterField();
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
    check(skillView.selected==5,"Keep the newly assigned skill on the paper card");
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
    check(keys.assign(Slot1+2,Ctrl+Alt+DIK_Q)==0,"Assign a chord to a slot");
    check(keys.assign(Wait,DIK_U)==0 && keys.assign(AreaMap,DIK_T)==0,"Move map and rest");
    world::inven_dude=hero;
    beginView(Screen::Inventory);show("assigned-keys");
    auto& areas=ui.areas;
    check(std::any_of(areas.begin(),areas.end(),[](auto& h){
        return h.action.v==Verb::Close && h.hint.find("Ctrl+Y")!=Str::npos;
    }),"Inventory close hint follows reassignment");
    auto first=bag.list[0].chosen();
    choose({Verb::Shortcut});show("slots-preview");
    check(bag.bind && SlotPicker{}.at(canvas().w/2,0,false)==-1,"Open real tray");
    choose({Verb::Shortcut,2},false,true);show("slots-clear");
    check(!assignment(hero,1) && bag.bind,"Clear a single assignment without closing");
    press(DIK_Q,true,false,true);
    check(assignment(hero,2)==first.pid && !bag.bind,"Press the remapped slot");
    auto cell=SlotPicker{}.cell(0,true);
    ui.mx=cell.cx();ui.my=cell.cy();ui.dragging=true;ui.pressed={Verb::Select,1};
    show("slots-drag");
    check(ui.hit(ui.mx,ui.my).action==Act{Verb::Shortcut,1},"Dragged row exposes the drop target");
    itemDrag(ui.pressed,ui.hit(ui.mx,ui.my).action,{});
    ui.dragging=false;ui.pressed={};
    check(assignment(hero,0)==bag.list[0].rows[1].pid && !bag.bind,"Drag directly from item list");
    itemDrag({Verb::Gear,1},{Verb::Shortcut,9},{});
    check(assignment(hero,8)==gear(hero,1)->protoId,"Equipped item to hotbar");
    bag.fresh();bag.focus=0;
    auto& rows=bag.list[0].rows;
    auto cash=std::find_if(rows.begin(),rows.end(),[](auto& row){return row.pid==moneyPid;});
    check(cash!=rows.end(),"Cash stack in the inventory");
    int cashIndex=int(cash-rows.begin());
    bag.list[0].select(cashIndex);show("cash-card");
    check(bag.selected().pid==moneyPid && !canBindItem(bag.selected()),"Cash is for transfers");
    check(std::none_of(areas.begin(),areas.end(),[](auto& h){
        return h.enabled && (h.action.v==Verb::ItemUse || h.action.v==Verb::Shortcut || h.action.v==Verb::Mark);
    }),"Cash card cannot use, bind or mark currency for sale");
    check(std::any_of(areas.begin(),areas.end(),[&](auto& h){
        return h.action==Act{Verb::Select,cashIndex} && h.hint.find("$"+num(bag.selected().qty))!=Str::npos;
    }),"Cash hint shows the selected balance");
    auto protectedSlot=assignment(hero,8);
    ui.dragging=true;ui.pressed={Verb::Select,cashIndex};
    show("cash-drag");
    check(ui.hit(cell.cx(),cell.cy()).action.v!=Verb::Shortcut,"Currency drag never covers the other pack with the slot strip");
    itemDrag(ui.pressed,{Verb::Shortcut,9},{});
    ui.dragging=false;ui.pressed={};
    itemClick({Verb::Shortcut},{},false);
    bindSlot(8);
    check(assignment(hero,8)==protectedSlot && !bag.bind,"Currency cannot overwrite an existing shortcut");
    auto box=first;box.kind=container;
    check(!canBindItem(box),"No shortcut for a container");
    show("cash-restored");choose({Verb::Quantity});
    check(bag.quantity==1 && bag.pending.v==Verb::Transfer,"Amount button never sends money before confirmation");
    press(DIK_2);press(DIK_3);show("cash-amount");
    check(bag.quantity==23 && partyMoney()==535,"Preview partial payment without changing balances");
    press(DIK_ESCAPE);show("cash-cancel");
    check(!bag.quantity && game::item_caps_total(hero)==387,"Cancel restores the original balance");
    choose({Verb::Select,cashIndex},false,true);show("cash-actions");
    choose({Verb::Quantity});press(DIK_2);press(DIK_3);press(DIK_RETURN);show("cash-paid");
    check(game::item_caps_total(hero)==364 && game::item_caps_total(friend1)==171 && partyMoney()==535,
        "Partial transfer from cash menu preserves party balance");
    choose({Verb::Transfer});show("cash-give");
    choose({Verb::Transfer},true);show("cash-repeated");
    check(game::item_caps_total(hero)==362,"Repeated clicks on the same stack are allowed");
    itemClick({Verb::Transfer},{2,0,0,0,false,true},false);show("cash-depleted");
    auto nextItem=bag.selected();
    check(nextItem.it && nextItem.pid!=moneyPid && game::item_caps_total(hero)==0,"Whole cash stack replaced by next item");
    check(ui.hit(1008,366).action.v==Verb::Transfer,"Give stays in the same position as the item changes");
    choose({Verb::Transfer},true);show("cash-after-double");
    check(nextItem.valid() && partyMoney()==535,"Second click never transfers an unrelated stack");
    press(DIK_I);check(!ui.lock,"Old inventory letter no longer closes it");
    press(DIK_Y,true);check(ui.lock && !nextScreenKey,"Custom chord closes inventory");
    ui=Panel{};current=nullptr;
    beginView(Screen::Journal);
    press(DIK_Z);check(pipView.tab==0,"Old rest binding ignored");
    press(DIK_U);check(pipView.tab==3,"New rest binding inside Pip-Boy");
    press(DIK_U);check(ui.lock,"Repeat rest key closes");
    ui=Panel{};current=nullptr;
    beginView(Screen::Area);
    press(DIK_TAB);check(!ui.lock,"Former map key no longer closes it");
    press(DIK_T);check(ui.lock,"New map key closes it");
    ui=Panel{};current=nullptr;
    check(keys.assign(GamePause,Ctrl+DIK_P)==0 && keys.assign(ControlsHelp,Alt+DIK_F4)<0 &&
        keys.assign(Bag,Shift+DIK_F8)<0 && keys.assign(Bag,DIK_RCONTROL)<0,"Protect system and fallback keys");
    check(key(DIK_F1,true) && key(DIK_F1,false) && fieldInput(-1)==315,"F1 opens native help loop");
    check(!key(DIK_LCONTROL,true) && key(DIK_P,true) && key(DIK_P,false) &&
        !key(DIK_LCONTROL,false) && fieldInput(-1)==16,"Original pause command");
    for(int n=1;n<CommandCount;++n)if(commands[n].original)
        check(engineEvent(commands[n].original)>0,"Native command translation "+num(n));
    leaveField();settings.apply();field.reset();
}
}
