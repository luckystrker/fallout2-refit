// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace refit {
// 800x600 and 1024x768. Preserve the native pixel height of the font: the
// optional comparison replaces the left module while both stocks stay accessible.
constexpr int slimWidth=792;
int inventoryWidth(){return screenW()<invW+6?slimWidth:invW;}
void itemBackdrop(Canvas& c) {
    if (!bag.compact()) {
        if (exchangeOpen())exchangeBackdrop(c);else inventoryBackdrop(c);
        return;
    }
    c.reset(slimWidth,invH);
    c.body({0,0,slimWidth,invH});
    c.metal({18,469,756,47});
    if (exchangeOpen()) {
        for(int x:{25,413}) {
            c.metal({x,17,350,447});c.glass({x+7,139,336,317});
        }
        c.part(114,{160,158,7,142},{390,42,7,402},false,true);
        c.screw(386,22);c.screw(386,445);
    } else {
        c.metal({18,17,336,447});c.metal({362,17,412,447});
        c.glass({370,139,396,317});
        c.part(114,{160,158,7,142},{354,42,7,402},false,true);
        c.screw(351,22);c.screw(351,445);
    }
}
// Draw an original-size group in a local buffer. Translate the controls by
// exactly the same offset as the pixels, without any secondary scaling.
template<class Draw> void panelAt(Rect from,int x,int y,Draw draw) {
    static Canvas temp;
    auto& c=canvas();std::swap(c,temp);
    c.reset(invW,invH);
    c.blit(temp,{x,y,from.w,from.h},from.x,from.y);
    size_t first=ui.areas.size();
    draw();
    std::swap(c,temp);
    c.blit(temp,from,x,y);
    for (size_t i=first;i<ui.areas.size();++i) {
        auto& hit=ui.areas[i].box;
        if (hit.w==invW && hit.h==invH) {hit={0,0,c.w,c.h};continue;}
        hit.x+=x-from.x;hit.y+=y-from.y;
    }
}
void slimInventory() {
    auto& c=canvas();
    if (bag.drawer) {
        panelAt(rightColumn,18,17,[] {canvas().metal(rightColumn);canvas().glass({770,55,320,292});drawInspector();});
    } else {
        panelAt(leftColumn,52,17,[] {canvas().metal(leftColumn);canvas().glass({27,55,250,160});drawRack();});
    }
    auto& list=bag.list[0];
    bool solo=party().size()<2 && !bag.twoBags && !bag.group;
    if(solo){
        if(list.path.empty())ui.header({372,25,392,26},tr("Инвентарь","Inventory"));
        else ui.keycap({372,25,392,26},{Verb::Back},tr("< Назад","< Back"));
    }else{
        inventoryHeading({372,25,184,26});
        ui.keycap({558,25,72,26},{Verb::Group},tr("Отряд","Party"),tr("Кто что несёт","Show items by owner"),bag.group);
        ui.keycap({632,25,132,26},{Verb::Display},bag.twoBags?tr("Экипировка","Equipment"):tr("Два рюкзака","Two packs"),switchPackHint(),bag.twoBags);
    }
    listControls({372,56,392,80},0);
    listRowsView({370,139,396,317},0,listRows,bag.group);
    ui.keycap({26,480,144,27},{Verb::Compact},bag.drawer?(bag.twoBags?tr("К рюкзакам","To packs"):tr("Экипировка","Equipment")):tr("Осмотр","Inspect"),tr("Пробел","Space"),bag.drawer);
    if(bag.twoBags && !inFight() && !bag.drawer)
        ui.keycap({173,480,143,27},{Verb::Transfer},giveLabel(),tr("Передать в другой рюкзак","Give to the other pack"),false,bag.selected().it);
    else if(!inFight() && party().size()>1 && !bag.twoBags)ui.keycap({173,480,143,27},{Verb::Other,1},tr("Кому: ","To ")+nameOf(bag.outgoing()),tr("Список получателей","Choose recipient"));
    else if(bag.drawer)ui.keycap({173,480,143,27},{Verb::Inspect},tr("Описание","Description"),tr("Открыть полное описание предмета","Read the full item description"),false,bag.selected().it);
    else ui.keycap({173,480,143,27},{Verb::More},tr("Действия","Actions"),tr("Меню предмета","Item menu"),false,bag.selected().it);
    c.slit({320,479,314,29});
    Str wallet=solo?tr("     Деньги $","     Cash $"):tr("     Отряд $","     Party $");
    c.text({332,479,291,29},ui.status.empty()?tr("Вес ","Weight ")+statsPair(burden(bag.who()),stat(bag.who(),12))+wallet+num(partyMoney()):ui.status,soft,1);
    ui.push({638,478,122,30},{Verb::Close},tr("Готово","Done"),tr("Закрыть инвентарь","Close inventory")+keys.closeHint(Bag));
}
void slimExchange() {
    exchangeLists();
    auto& c=canvas();
    auto pane=[&](int index,int x) {
        auto& stock=bag.list[index];
        if (!stock.path.empty()) {
            auto* folder=stock.resolve(index?contact():bag.who());
            ui.keycap({x,25,334,26},{Verb::Back,0,index},"< "+nameOf(folder));
        } else if (!index && !multipleOwners()) {
            ui.header({x,25,334,26},nameOf(bag.who()));
        } else if (!index) {
            selector({x,25,trading()?246:334,26},bag.owner,Verb::Source,bag.group?tr("Отряд","Party"):nameOf(bag.who()));
            if (trading())ui.keycap({x+249,25,84,26},{Verb::Group},tr("Все","All"),tr("Рюкзаки отряда","Party packs"),bag.group);
        } else ui.header({x,25,334,26},nameOf(contact()).empty()?tr("Добыча","Loot"):nameOf(contact()));
        listControls({x,56,333,79},index);
        listRowsView({x-2,139,336,317},index,listRows,!index && bag.group);
    };
    if(!bag.drawer)pane(0,34);
    else panelAt({centerX,17,364,447},20,17,[] {
        canvas().metal({centerX,17,364,447});
        if(trading()) {
            canvas().glass({386,55,344,139});
            canvas().glass({386,197,344,139});drawTerms();
        } else {canvas().glass({398,55,320,292});drawLootInfo();}
    });
    pane(1,422);
    ui.keycap({26,480,148,27},{Verb::Compact},bag.drawer?tr("К спискам","To lists"):trading()?tr("Сделка","Offer"):tr("Осмотр","Inspect"),tr("Пробел","Space"),bag.drawer);
    if(bag.drawer)ui.keycap({177,480,145,27},{Verb::Inspect},tr("Описание","Description"),tr("Открыть полное описание предмета","Read the full item description"),false,bag.selected().it);
    else if (trading())ui.push({177,480,145,27},{Verb::Deal},tr("Обменять","Trade"),tr("Заключить сделку","Complete the trade"),!offer.empty());
    else ui.push({177,480,145,27},{Verb::TakeAll},tr("Забрать всё","Take all"),takeHint(),lootAvailable());
    // The bottom action takes all items to the selected party member even if
    // a left-hand row is selected. A single transfer follows that row instead.
    Rect info{326,479,307,29};
    bool chooser=!trading() && !bag.drawer && multipleOwners();
    if(chooser && ui.status.empty()){
        ui.keycap(info,{Verb::Owner},takeRecipient(),tr("Выбрать, кто забирает добычу","Choose who takes the loot"));
    }else{
        c.slit(info);
        Str desc=trading()?tr("Мы $","Us $")+num(offer.leftValue())+tr("   Они $","   Them $")+num(offer.rightValue())+"   "+signedNum(offer.delta()):
            bag.drawer?transferSummary(true):takeRecipient();
        c.text(info.inner(5),ui.status.empty()?desc:ui.status,trading() && offer.delta()?amber:green,1);
        if(chooser)ui.add(info,{Verb::Owner},takeHint());
    }
    ui.push({637,478,126,30},{Verb::Close},ui.kind==Screen::Trade?tr("К диалогу","Talk"):tr("Готово","Done"));
    if (offer.capacity || offer.amount || offer.warning) {
        ui.areas.clear();
        panelAt({350,0,416,invH},188,0,[] {
            drawExchangeModal();
        });
    } else drawExchangeModal();
}
void paintItems() {
    if (exchangeOpen()) {
        if (bag.compact())slimExchange();else drawExchange();
    } else {
        bag.rebuild();
        if(bag.compact())slimInventory();else drawInventory();
        drawItemModal();
    }
}
} // namespace refit
