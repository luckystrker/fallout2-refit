// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace scene {
using namespace refit;
Obj* findIn(Obj* bag,int pid,int skip=0){
    for(int i=0;i<bag->invenSize;++i) {
        auto* candidate=bag->invenTable[i].object;
        if(candidate->protoId==pid && skip--==0)return candidate;
    }
    return nullptr;
}
void distribution(){
    setup();settings.defaults();settings.apply();
    auto* previous=world::partyMemberList;
    fo::ObjectListData team[3]{};
    Obj* vic=personAt(23,5,"Вик");
    team[0].object=hero;team[1].object=friend1;team[2].object=vic;
    world::partyMemberList=team;world::partyMemberCount=3;
    world::target_stack[0]=chest;
    item(friend1,40,29,drug,"Стимулятор",0,175,5);
    beginView(Screen::Loot);show("loot-initial");
    {
        ui.mx=476;ui.my=446;
        auto above=ui.hintBounds(204,32);
        check(above.bottom()<ui.my && above.y>=3,"Trade and loot hints leave room for the result");
        ui.mx=canvas().w-6;ui.my=10;
        auto below=ui.hintBounds(390,102);
        check(below.y>ui.my && below.right()<=canvas().w-3,"Wide hint fits in the top corner");
        ui.mx=ui.my=-1;
    }
    auto actionAvailable=[](Verb id){
        for(auto& area:ui.areas)if(area.action.v==id && area.enabled)return true;
        return false;
    };
    auto stockOf=[](int kind){
        auto& rows=bag.list[1].rows;
        for(int i=0;i<int(rows.size());++i)if(rows[i].kind==kind)return i;
        return -1;
    };
    world::partyMemberCount=1;
    choose({Verb::Select,stockOf(misc),1},false,true);show("loot-single");
    check(!actionAvailable(Verb::Hand) && !actionAvailable(Verb::PassTo) && actionAvailable(Verb::Quantity),
        "One actor, a stack of cash: no alternate recipient or weapon comparison");
    press(DIK_ESCAPE);world::partyMemberCount=3;show("loot-team");
    choose({Verb::Source,1});show("loot-sulik");
    choose({Verb::Select,3,0});show("loot-pass");
    choose({Verb::PassTo});show("loot-send");
    check(offer.giving && offer.capacity,"Direct companion picker");
    choose({Verb::TransferTo,2});show("loot-count");
    check(bag.quantity==1 && !offer.capacity && !offer.giving && bag.pending.v==Verb::TransferTo,"Pending recipient");
    press(DIK_3);press(DIK_RETURN);show("loot-given");
    check(quantityOf(friend1,40)==2 && quantityOf(vic,40)==3 && quantityOf(hero,40)==4 && quantityOf(chest,40)==0,
        "Transfer between companions without staging in player or container");
    choose({Verb::PassTo});show("loot-send-again");
    choose({Verb::TransferTo,2});show("loot-count-again");
    world::partyMemberCount=2;press(DIK_RETURN);world::partyMemberCount=3;
    check(quantityOf(friend1,40)==2 && quantityOf(vic,40)==3 && quantityOf(hero,40)==4,"Missing receiver never falls back to player");
    preview::stats[friend1][12]=burden(friend1);
    bag.list[1].query="zzz";show("loot-filtered");
    check(actionAvailable(Verb::TakeAll),"Filters do not disable taking all eligible items");
    choose({Verb::TakeAll});show("loot-full");
    check(offer.capacity && offer.allWeight==4 && chest->invenSize==3,"No partial haul into full bag");
    choose({Verb::TransferTo,2});show("loot-retrieved");
    check(!chest->invenSize && quantityOf(vic,4)==1 && quantityOf(vic,29)==3 &&
        !quantityOf(friend1,29) && bag.owner==2,"Filtered take all only from this body to one recipient");
    check(!actionAvailable(Verb::TakeAll),"No Take all on an empty container");
    bagView.leave();world::target_stack[0]=trader;
    beginView(Screen::Trade);show("trade-open");
    choose({Verb::Select,0,1});choose({Verb::Compare});show("trade-pin");
    check(bag.tradeCard && bag.selected().kind==weapon,"Pinned inspection");
    choose({Verb::Recipient,1});show("trade-recipient");choose({Verb::TransferTo,2});show("trade-vic");
    check(bag.receiver()==vic && bag.selected().kind==weapon && offer.empty(),"Inspect the same item as another character");
    int hand=bag.hand;choose({Verb::Hand});show("trade-alt");
    check(bag.hand!=hand,"Hand selector on anchored comparison");
    choose({Verb::Transfer});show("trade-next");
    check(offer.goods[1].size()==1,"Reserve item without closing inspection");
    press(DIK_ESCAPE);show("trade-back");
    check(!bag.tradeCard && !ui.lock && offer.goods[1].size()==1,"Close comparison and keep the deal");
    bagView.leave();beginView(Screen::Trade,800,480);show("shop-compact");
    choose({Verb::Select,0,1},false,true);show("shop-actions");choose({Verb::Compare});show("shop-comparison");
    check(bag.drawer && bag.tradeCard,"Compact screen opens the same inspector");
    press(DIK_ESCAPE);press(DIK_ESCAPE);show("shop-both-lists");
    hand=bag.hand;
    choose({Verb::Select,stockOf(weapon),1},false,true);show("shop-right-click");
    choose({Verb::Hand});show("shop-other-hand");
    check(bag.drawer && bag.tradeCard && bag.hand!=hand,"Context action shows the alternate hand immediately");
    press(DIK_ESCAPE);press(DIK_ESCAPE);show("shop-no-pin");
    choose({Verb::Select,stockOf(ammo),1},false,true);show("shop-ammobox");
    check(!actionAvailable(Verb::Hand) && !actionAvailable(Verb::Compare) && actionAvailable(Verb::Inspect),
        "No equipment comparison for merchandise that cannot be equipped");
    bagView.leave();beginView(Screen::Inventory);bag.twoBags=true;show("pack-team");
    check(ui.hit(148,34).action.v==Verb::Other,"A third traveler enables a second pack selector");
    choose({Verb::Other,1});show("pack-team-picker");
    choose({Verb::TransferTo,2});show("pack-team-vic");
    check(bag.who()==hero && bag.receiver()==vic && !bag.focus,"Only the selected side changes");
    // A real, nested container must be the drag destination, while carrying
    // capacity continues to be checked against the person holding it.
    auto* backpack=item(hero,820,17,container,"Рюкзак",1,20);
    backpack->owner=hero;
    bag.list[0].path.emplace_back(backpack->id,backpack->protoId);
    bag.rebuild();bag.focus=1;
    check(bag.outgoing()==backpack,"A visible nested bag is the incoming destination");
    auto* knife=findIn(vic,4);int maxWeight=preview::stats[hero][12];
    preview::stats[hero][12]=burden(hero);
    check(knife && !moveRow(describe(vic,knife),bag.outgoing(),1) && contains(vic,knife),
        "A secondary container cannot bypass its owner's weight limit");
    preview::stats[hero][12]=maxWeight;
    check(moveRow(describe(vic,knife),bag.outgoing(),1) && contains(backpack,knife),
        "Transfer into the open container without routing through the wrong inventory");
    bag.rebuild();bag.focus=0;
    check(bag.outgoing()==vic && moveRow(bag.selected(),bag.outgoing(),1) && contains(vic,knife) &&
          !contains(backpack,knife),"Transfer from the nested view back into the second pack");
    bagView.leave();world::partyMemberList=previous;world::partyMemberCount=2;
    ui=Panel{};current=nullptr;
}
void combatBags(){
    setup();settings.defaults();settings.apply();
    auto* hisGun=item(friend1,10,2,weapon,"Пистолет-пулемёт",7,800,1);
    auto* stock=item(friend1,29,30,ammo,"Патроны",1,40,2);
    auto* mine=findIn(hero,29);
    int had=hisGun->item.charges,boxes=quantityOf(friend1,29);
    preview::flags=sfall::COMBAT|sfall::PCOMBAT;
    beginView(Screen::Inventory);
    bag.group=true;show("fight-bag");
    auto pos=[&](Obj* it){
        auto& list=bag.list[0].rows;
        return int(std::find_if(list.begin(),list.end(),[&](auto& r){return r.it==it;})-list.begin());
    };
    bag.list[0].select(pos(med));bag.popup=true;bag.popupX=700;bag.popupY=503;
    drawItemModal();
    check(std::none_of(ui.areas.begin(),ui.areas.end(),[](auto& area){return area.action.v==Verb::Unload;}) &&
          std::any_of(ui.areas.begin(),ui.areas.end(),[](auto& area){return area.action.v==Verb::Shortcut;}),
          "Drug actions include quick slots and never offer unloading");
    bag.list[0].select(pos(hisGun));drawItemModal();
    check(std::any_of(ui.areas.begin(),ui.areas.end(),[](auto& area){return area.action.v==Verb::Unload && !area.enabled;}),
          "Companion firearms keep the action disabled out of turn");
    bag.popup=false;
    auto hp=hero->critter.health;
    for(int result:{-1,0}){
        preview::doseResult=result;
        useThing(describe(hero,med,4));
        check(contains(hero,med,4) && hero->critter.health==hp,"Do not remove a rejected dose in inventory");
    }
    preview::doseResult=1;
    ui.status.clear();
    itemDrag({Verb::Select,pos(mine)},{Verb::Select,pos(hisGun)},{2,0});
    check(hisGun->item.charges==had && mine->item.charges==24 && !ui.status.empty(),"Group view cannot reload a teammate from another backpack");
    check(!reload(friend1,hisGun,stock) && !moveRow(describe(hero,med,4),friend1,2),"Combat locks transfers and non-active equipment");
    check(!wear(describe(friend1,hisGun),1),"Reviewing teammate cannot equip it");
    bag.group=false;bag.owner=1;bag.recipient=0;show("fight-sulik");
    check(std::none_of(ui.areas.begin(),ui.areas.end(),[](auto& a){
        return a.enabled && a.action.v==Verb::Other;
    }),"Do not offer an unavailable combat recipient");
    itemClick({Verb::Select,3},{2,1,650,240},false);show("fight-disabled");
    check(std::none_of(ui.areas.begin(),ui.areas.end(),[](auto& a){
        return a.enabled && (a.action.v==Verb::Transfer || a.action.v==Verb::ItemUse || a.action.v==Verb::Unload || a.action.v==Verb::Drop);
    }),"Read-only active-item menu on a companion's pack");
    bagView.leave();world::obj_dude=world::inven_dude=friend1;
    check(reload(friend1,hisGun,stock) && hisGun->item.charges>had && quantityOf(friend1,29)<=boxes,"Same action is allowed on the companion's turn");
    check(!reload(hero,pistol,mine),"Original protagonist is now read-only too");
    world::obj_dude=world::inven_dude=hero;preview::flags=0;
    ui=Panel{};current=nullptr;
}
void quotedPrices(){
    setup();preview::flags=0;preview::failTransaction=0;
    world::target_stack[0]=trader;
    auto* table=world::btable;
    auto* ammoStock=findIn(trader,29);
    ammoStock->item.charges=6;
    auto* knife=item(trader,4,12,weapon,"Нож",1,40,1);
    auto* pipe=item(trader,810,4,weapon,"Самопал",11,203,1);
    preview::func::priceNumerator=7;preview::func::priceDenominator=3;
    auto stock=[](Obj* what){
        for(auto& r:bag.list[1].rows)if(r.it==what)return r;
        throw std::runtime_error("Missing stock for quote");
    };
    beginView(Screen::Trade);
    show("trade-price");bag.focus=1;
    check(stock(pipe).unitPrice()==473 && stock(knife).unitPrice()==93,"Displayed asking price includes the game's markup");
    int calls=preview::func::priceCalls;
    exchangeLists();
    check(preview::func::priceCalls==calls,"Hover redraws do not repeatedly call the game for prices");
    check(stock(ammoStock).unitPrice()==23 && stock(ammoStock).totalPrice()==770,"Quote partial first pack and eight full ones");
    check(offer.deposit(1,stock(knife),1),"Reserve knife");
    exchangeLists();
    int surcharge=stock(pipe).unitPrice();
    check(offer.npc==93 && surcharge==474,"First price and next increment");
    check(offer.deposit(1,stock(pipe),1),"Reserve pipe rifle");
    exchangeLists();
    check(offer.npc==567 && offer.goods[1][1].totalPrice()==surcharge,"Buyer sees the exact increment");
    check(offer.deposit(1,stock(ammoStock),1),"Reserve first partial pack");
    exchangeLists();
    int before=offer.npc,increment=exchangePrice(stock(ammoStock),3);
    check(stock(ammoStock).qty==8 && stock(ammoStock).unitPrice()>=93 && increment>=279,
        "Remainder is priced in full packs, after rounding");
    offer.deposit(1,stock(ammoStock),3);exchangeLists();
    int sum=0;for(auto& row:offer.goods[1])sum+=row.totalPrice();
    check(offer.npc==before+increment && offer.npc==sum,"Line totals include the last dollar of rounding");
    bag.focus=3;
    int refund=exchangePrice(offer.goods[1][1],1);
    offer.withdraw(1,1,1);exchangeLists();
    check(offer.npc==sum-refund && world::btable==table && !table->invenSize &&
        ammoStock->item.charges==6 && quantityOf(trader,29)==9,"Removing an item reprices without touching native stocks");
    preview::func::priceNumerator=2;preview::func::priceDenominator=1;
    bagView.leave();ui=Panel{};current=nullptr;
}
void stacks(){
    quotedPrices();
    setup();preview::flags=0;preview::failTransaction=0;
    auto* guns=item(friend1,810,4,weapon,"Пистолет",3,200,4);
    guns->item.charges=0;
    auto* bullets=item(friend1,29,30,ammo,"Патроны",1,48,3);
    bullets->item.charges=6;
    check(roundsOf(friend1,29)==54,"One partial plus two full packs");
    check(reload(friend1,guns,bullets),"Reload a stored weapon");
    auto* spareGuns=findIn(friend1,810);
    check(guns->item.charges==6 && roundsOf(friend1,29)==48 && contains(friend1,guns,1) && !contains(friend1,guns,2),
        "Only one representative reloaded");
    check(spareGuns && spareGuns!=guns && spareGuns->item.charges==0 && contains(friend1,spareGuns,3),"Other guns unchanged");
    preview::rejectWield=true;
    check(!wieldSingle(friend1,spareGuns,true) && contains(friend1,spareGuns,3) && !gear(friend1,1),"Refusal restores an ordinary stack");
    preview::rejectWield=false;
    check(wieldSingle(friend1,spareGuns,true) && gear(friend1,1)==spareGuns && !contains(friend1,spareGuns,2),"Only one weapon equipped");
    check(quantityOf(friend1,810)==4 && contains(friend1,findIn(friend1,810),2),"Reserve and loaded copy survive wielding");
    auto* part=findIn(friend1,29);part->item.charges=6;
    auto row=describe(friend1,part,2);
    check(row.rounds()==30 && row.stackCost()==60,"Cost proportional to first magazine");
    auto* other=findIn(hero,29);
    world::target_stack[0]=trader;
    beginView(Screen::Trade);
    bag.group=true;
    check(offer.deposit(0,row,1),"Reserve partial clip");
    exchangeLists();
    auto& list=bag.list[0].rows;
    auto rest=std::find_if(list.begin(),list.end(),[part](const Row& r){return r.it==part;});
    check(rest!=list.end() && rest->qty==1 && rest->rounds()==24 && rest->stackCost()==48 &&
        offer.goods[0][0].stackCost()==12 && offer.goods[0][0].rounds()==6,"The remaining stock starts with a full pack");
    check(!offer.deposit(0,describe(hero,other,3),1),"No ambiguous owner on rollback");
    int wallets=funds(),seller=spendable(trader);
    preview::failTransaction=1;completeDeal(false);
    check(funds()==wallets && spendable(trader)==seller && roundsOf(friend1,29)==30 &&
        !world::ptable->invenSize && !world::btable->invenSize,"Reject restores rounds and payments");
    preview::failTransaction=0;
    check(offer.deposit(0,describe(friend1,findIn(friend1,29),2),2),"Sell partial plus full clip");
    bag.recipient=1;offer.quote();
    check(offer.cash==-60 && !offer.delta(),"Count the first pack once");
    completeDeal(false);
    check(spendable(hero)==447 && spendable(friend1)==148 && !roundsOf(friend1,29) &&
        roundsOf(trader,29)==9*24+30,"Proceeds go to protagonist independent of the shopping recipient");
    auto* hammer=findIn(friend1,6);auto* duplicate=findIn(hero,6);
    hammer->id=123;duplicate->id=0x10007b;
    mark(describe(friend1,hammer),Verb::Mark);
    check(describe(friend1,hammer).junk && !describe(hero,duplicate).junk,"Item marks check full identity before a mass sale");
    bagView.leave();ui=Panel{};current=nullptr;
}
}
