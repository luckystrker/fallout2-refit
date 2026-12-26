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
void stacks(){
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
