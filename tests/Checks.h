// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace scene {
using namespace refit;
using preview::check;
Obj *hero=nullptr,*friend1=nullptr,*trader=nullptr,*chest=nullptr,*pistol=nullptr,*med=nullptr;
Obj* object(int pid,int fid,Str name) {
    auto& a=preview::objects.emplace_back();
    a.id=10000+int(preview::objects.size());
    a.protoId=static_cast<fo::ProtoID>(pid);
    a.artFid=fid;
    preview::names[&a]=name;
    preview::title[pid]=name;
    return &a;
}
Obj* personAt(int pid,int fid,Str name,int hp=32) {
    Obj* p=object(0x1000000+pid,0x1000000+fid,name);
    p->critter.health=hp;
    p->critter.movePoints=9;
    preview::stats[p]={6,7,5,4,8,8,6,42,9,15,0,0,150,3,12,10,4,7};
    return p;
}
void put(Obj* p,Obj* o,int n=1) {
    auto& b=preview::bags[p];
    b.push_back({o,n});
    p->invenTable=b.data();
    p->invenSize=p->invenMax=int(b.size());
}
// Test IDs isolate mutable data between scenarios. Resolve graphics from
// the installed item prototypes, including RP's alternate inventory art.
int fixtureArt(int id,int fallback){
    switch(id){
        case 8:id=7;break;case 9:id=8;break;case 10:id=9;break;
        case 14:id=20;break;case 18:id=313;break;case 20:id=25;break;case 21:id=26;break;
        case 29:id=30;break;case 36:id=29;break;case 74:id=21;break;case 123:id=19;break;
        case 531:id=46;break;case 665:id=82;break;
    }
    auto it=preview::files.find(-20000-id);
    if(it!=preview::files.end() && it->second.size()>=56){
        int icon=preview::u32(&it->second[52]);
        if((icon>>24)==7 && preview::files.count(icon))return icon;
    }
    return (7<<24)|fallback;
}
Obj* item(Obj* owner,int pid,int fid,int kind,Str name,int wt,int cost,int count=1,Str desc={}) {
    auto* o=object(pid,0,name);
    auto& it=preview::proto[pid].item;
    it.type=static_cast<decltype(it.type)>(kind);
    it.inventoryFid=fixtureArt(pid,fid);
    it.weight=wt; it.cost=cost;
    preview::desc[pid]=desc;
    if (owner) put(owner,o,count);
    if (kind==weapon) {
        it.flagsExt=fid==2?0x76:fid==4?6:0x43;
        auto& gun=it.weapon;gun.movePointCost[1]=6;
        gun.minDamage=pid==8?3:5;gun.maxDamage=pid==8?10:12;
        gun.movePointCost[0]=pid==8?4:5;gun.minStrength=3;
        gun.maxRange[0]=pid==8?2:25;
        if(fid==4 || fid==2) {
            gun.ammoPid=static_cast<fo::ProtoID>(29); gun.maxAmmo=fid==4?12:30;
            o->item.ammoPid=static_cast<fo::ProtoID>(29);o->item.charges=7;
        }
    }
    if(kind==ammo) {
        it.ammo.damageMult=1;it.ammo.damageDiv=2;it.ammo.packSize=24;
        o->item.charges=24;
    }
    return o;
}
void setup() {
    const auto& palette=preview::files.at(-10);
    for(int i=0;i<256;++i) {
        world::cmap[i].R=palette[i*3];
        world::cmap[i].G=palette[i*3+1];
        world::cmap[i].B=palette[i*3+2];
    }
    world::scr_size.offx=1279;world::scr_size.offy=719;
    hero=personAt(1,11,"Избранный");
    friend1=personAt(17,12,"Сулик",38);
    trader=personAt(33,5,"Мейда Бакнер");
    world::inven_dude=world::obj_dude=hero;
    world::i_fid=hero->artFid;
    static fo::ObjectListData members[2]{};
    members[0].object=hero;members[1].object=friend1;
    world::partyMemberList=members;
    world::partyMemberCount=2;
    auto& worn=preview::worn[hero];
    world::i_worn=worn[0]=item(nullptr,1,3,armor,"Кожаная броня",8,700);
    world::i_rhand=worn[1]=item(nullptr,8,13,weapon,"Копьё",4,80,1,"Обычное охотничье копьё.");
    world::i_lhand=worn[2]=item(nullptr,4,12,weapon,"Нож",1,40);
    pistol=item(hero,9,4,weapon,"10-мм пистолет",3,250,1,
        "Простой и надёжный полуавтоматический пистолет. В магазине помещается двенадцать патронов.");
    med=item(hero,40,29,drug,"Стимулятор",0,175,4,"Стимулятор заживления ран в одноразовом шприце.");
    item(hero,29,30,ammo,"10-мм бронебойные",1,40,3);
    item(hero,41,40,misc,"Деньги",0,1,387);
    item(hero,74,20,weapon,"Кастет",1,40);
    item(hero,47,42,misc,"Аптечка",2,150);
    item(hero,20,26,weapon,"Осколочная граната",1,150,2);
    item(hero,6,5,weapon,"Кувалда",12,120);
    item(hero,14,19,weapon,"Лом",5,65);
    item(hero,21,27,weapon,"Плазменная граната",1,200);
    item(hero,123,17,misc,"Камень",1,5);
    item(hero,2,1,armor,"Металлическая броня",35,1200);
    item(friend1,41,40,misc,"Деньги",0,1,148);
    item(friend1,6,5,weapon,"Кувалда",12,120);
    item(friend1,4,12,weapon,"Нож",1,40);
    item(trader,10,2,weapon,"10-мм пистолет-пулемёт",7,800,1,"Оружие ближнего боя.");
    item(trader,29,30,ammo,"10-мм бронебойные",1,40,9);
    item(trader,36,31,ammo,"10-мм экспансивные",1,70,5);
    item(trader,18,18,weapon,"Револьвер .44",4,600);
    item(trader,40,29,drug,"Стимулятор",0,175,6,"Стимулятор заживления ран в одноразовом шприце.");
    item(trader,41,40,misc,"Деньги",0,1,81);
    item(trader,1,3,armor,"Кожаная броня",8,700);
    chest=item(nullptr,15,17,container,"Сундук",0,0);
    item(chest,4,12,weapon,"Нож",1,40,1,"Заточенный нож с костяной рукоятью.");
    item(chest,29,30,ammo,"10-мм бронебойные",1,40,3);
    item(chest,41,40,misc,"Деньги",0,1,17);
    world::btable=object(400,0,"");
    world::ptable=object(401,0,"");
    setPref('F',40,1);setPref('J',14,1);
}
void begin(Screen k,int w=invW,int h=invH) {
    ui=Panel{};ui.kind=k;ui.english=gameEnglish;ui.surface.raster.reset(w,h);
    ui.surface.rect=centerRect(w,h,0);
}
void save(const Str& name) {
    auto& raster=canvas();
    check(!ui.areas.empty(),name+" has no controls");
    for (auto& a:ui.areas) {
        auto b=a.box;
        if (b.x<0 || b.y<0 || b.right()>raster.w || b.bottom()>raster.h || b.w<=0 || b.h<=0)
            throw std::runtime_error(name+" hitbox "+num(int(a.action.v))+" at "+statsPair(b.x,b.y)+" "+statsPair(b.w,b.h));
    }
    preview::dump(name,raster.px,raster.w,raster.h);
}
void items(const Str& name) {
    ui.areas.clear();canvas()=ui.background;
    paintItems();
    save(name);
}
void inventory() {
    check(!sprites.get(0x1000000+11,3).data.empty(),"Actor sprite");
    check(!sprites.get(0x7000004).data.empty(),"Inventory sprite");
    begin(Screen::Inventory);
    bag.init();
    inventoryBackdrop(ui.background);
    items("inventory");
    for(int w:{800,1024}) {
        world::scr_size.offx=w-1;world::scr_size.offy=w==800?599:767;
        check(inventoryWidth()==slimWidth,"Readability under 1122 px");
        begin(Screen::Inventory,inventoryWidth());itemBackdrop(ui.background);items("bag-small");
        bag.drawer=true;items("details-small");bag.drawer=false;
        bag.twoBags=true;items("packs-small");
        check(ui.hit(455,37).action.v==Verb::Source && ui.hit(225,493).action.v==Verb::Transfer,
            "Small two-pack view exposes its owner and direct transfer");
        bag.twoBags=false;
    }
    world::scr_size.offx=1279;world::scr_size.offy=719;
    begin(Screen::Inventory);itemBackdrop(ui.background);items("inventory");
    check(bag.list[0].rows.size()==12,"Stable bag size");
    bag.list[0].query="стИм";
    bag.edit=0;items("find");
    check(bag.selected().it==med && bag.list[0].rows.size()==1,"Russian search");
    check(ui.hit(830,232).action.v==Verb::Inspect && ui.hit(830,232).hint.empty() && bag.detailLimit==0,
        "A complete short description never covers its own card with a tooltip");
    itemScroll({Verb::Inspect},20);
    check(!bag.detailOffset,"Do not scroll a short description off the screen");
    auto previous=preview::desc[40];
    for(int n=0;n<18;++n)preview::desc[40]+=previous;
    items("pack-long");
    check(bag.detailLimit>0 && !ui.hit(830,232).hint.empty(),"A clipped description has a reading hint");
    itemScroll({Verb::Inspect},1000);
    check(bag.detailOffset==bag.detailLimit,"Scrolling stops at the last full reading page");
    preview::desc[40]=previous;
    bag.fresh();bag.edit=-1;bag.list[0].clearFilters();
    bag.twoBags=true;items("party-bags");
    check(!bag.list[1].rows.empty(),"Second inventory");
    check(ui.hit(380,36).action.v==Verb::Source && ui.hit(160,36).action.v!=Verb::Source &&
          ui.hit(417,487).action.v!=Verb::Other,"Only the matching column changes the owner");
    check(bag.outgoing()==friend1 && giveLabel().front()=='<',"Transfer points at the other pack");
    bag.focus=1;
    check(bag.outgoing()==hero && giveLabel().back()=='>',"Reverse transfer points back at the main pack");
    itemClick({Verb::Source,1},{2,0},false);bag.rebuild();
    check(bag.who()==friend1 && bag.receiver()==hero && !bag.focus,"Two owners never show the same pack");
    itemClick({Verb::Source,-1},{2,0},false);bag.rebuild();
    bag.twoBags=false;bag.popup=true;bag.popupX=580;bag.popupY=210;
    items("item-actions");
    itemClick({Verb::Inspect},{2,0},false);items("item-details");
    itemKey({0,DIK_ESCAPE});
    itemClick({Verb::Other,1},{2,0},false);items("recipient");
    itemClick({Verb::TransferTo,1},{2,0},false);
    check(!bag.modal() && bag.recipient==1,"Recipient selection");
    itemClick({Verb::Select,1},{2,0,0,0,true},false);items("item-count");
    check(bag.quantity==1,"Open stack dialog");
    itemKey({0,DIK_3});itemKey({0,DIK_RETURN});
    check(quantityOf(friend1,40)==3 && quantityOf(hero,40)==1,"Partial stack transfer");
    check(moveRow(describe(friend1,friend1->invenTable[3].object,3),hero,3),"Return items");
    check(quantityOf(hero,40)==4,"Transfer back");
    bag.rebuild();
    itemKey({0,DIK_F,0,0,true});itemKey({0,DIK_C});itemKey({0,DIK_N});
    check(bag.list[0].query=="ст","Russian field key mapping");
    itemKey({0,DIK_ESCAPE});
    check(!ui.lock && bag.edit==-1,"Escape consumes search first");
    check(normalized("10 ММ") == normalized("10мм") && normalized("копье")==normalized("Копьё"),"Search folding");
}
void exchange() {
    world::target_stack[0]=chest;
    begin(Screen::Loot);bag.init();bag.focus=1;bag.recipient=0;
    check(exchangeAllowed(Screen::Loot),"Opening a container");
    world::gIsSteal=1;
    check(!exchangeAllowed(Screen::Loot),"Do not bypass stealing");
    world::gIsSteal=0;
    exchangeBackdrop(ui.background);items("loot");
    bag.list[1].select(1);items("loot-recipient");
    auto target=ui.hit(636,37);
    check(target.action.v==Verb::Owner && target.enabled,"Loot recipient is reachable from the card");
    exchangeClick(target.action,{2,0},false);check(offer.capacity,"Open the capacity picker");
    exchangeClick({Verb::TransferTo,1},{2,0},false);
    check(bag.who()==friend1 && !offer.capacity && bag.list[1].cursor==1,"Change receiver without losing the source row");
    world::target_stack[0]=trader;
    begin(Screen::Trade);bag.init();bag.focus=1;bag.recipient=0;
    exchangeBackdrop(ui.background);items("trade-empty");
    check(exchangeAllowed(Screen::Trade),"Empty barter tables");
    check(offer.deposit(0,describe(hero,pistol),1),"Reserve item");
    check(!offer.deposit(0,describe(hero,pistol),1),"No duplicate sale");
    check(offer.deposit(1,describe(trader,trader->invenTable[4].object,6),1),"Reserve purchase");
    items("trade");
    check(offer.delta()==0 && offer.cash==100,"Automatic change");
    check(contains(hero,pistol) && funds()==535,"No transfers before confirmation");
    ui.over={Verb::Select,0,1};ui.lastHover=nowMs()-600;
    items("trade-compare");ui.over={};
    preview::failTransaction=1;
    completeDeal(false);
    check(contains(hero,pistol) && funds()==535 && quantityOf(trader,40)==6 && world::btable->invenSize==0 &&
        world::ptable->invenSize==0,"Rollback engine refusal");
    check(offer.deposit(0,describe(hero,pistol),1),"Sell after refusal");
    offer.quote();completeDeal(false);
    check(offer.warning && offer.delta()==169 && funds()==535,"Insufficient change warning");
    items("trade-warning");
    begin(Screen::Trade,slimWidth);itemBackdrop(ui.background);
    items("warning-small");dismissExchangeModal();
    items("trade-small");
    bag.drawer=true;items("offer-small");bag.drawer=false;
    offer.clear();preview::failTransaction=0;
    auto* shells=trader->invenTable[2].object;
    auto count=quantityOf(trader,36);
    check(offer.deposit(1,describe(trader,shells,count),3),"Buy with pooled money");
    bag.recipient=1;
    offer.quote();check(offer.cash==420,"Party price independent of recipient");
    preview::refusedAt=preview::moved+3;
    completeDeal(false);
    check(spendable(hero)==387 && spendable(friend1)==148 && quantityOf(trader,36)==count &&
        world::ptable->invenSize==0,"Failed last deposit undoes both wallets");
    check(offer.deposit(1,describe(trader,shells,count),3),"Buy with pooled money retry");
    offer.quote();completeDeal(false);
    check(quantityOf(friend1,36)==3 && quantityOf(trader,36)==count-3 &&
        funds()==115 && !spendable(hero) && spendable(trader)==501,"Party paid hero first, purchase to companion");
    offer.clear();
}
}
