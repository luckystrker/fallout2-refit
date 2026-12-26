// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

namespace refit {
bool quoting=false;
bool pricingForHero() {return quoting;}
bool exchangeOpen() {return ui.kind==Screen::Loot || ui.kind==Screen::Trade;}
bool trading() {return ui.kind==Screen::Trade && !world::dialog_target_is_party;}
Obj* contact() {return world::target_stack[0];}
bool multipleOwners() {
    auto team=party();
    return std::count_if(team.begin(),team.end(),[](Obj* p){return p!=contact();})>1;
}
bool exchangeAllowed(Screen k) {
    Obj* other=contact();
    if (!other || !world::inven_dude || world::curr_stack || world::target_curr_stack) return false;
    if (k==Screen::Trade)
        return other->IsCritter() && world::ptable && world::btable &&
            !world::ptable->invenSize && !world::btable->invenSize;
    // Use the game's original stealing, pickpocketing and scripted interactions.
    if (world::gIsSteal || inFight()) return false;
    if (other->IsCritter()) return other->critter.IsDead() || isMember(other);
    return other->Type()==fo::OBJ_TYPE_ITEM && game::item_get_type(other)==container;
}
constexpr int offerRows=4;
int spaceFor(int pane) {return pane<2?listRows:offerRows;}
int spendable(Obj* p) {
    if (!p) return 0;
    int n=0;
    for (int i=0;i<p->invenSize;i++) {
        auto o=p->invenTable[i];
        if (o.object && o.object->protoId==moneyPid && !(o.object->flags&(wornMask|1))) n+=o.count;
    }
    return n;
}
int funds() {
    int n=0;
    for (auto* p:party()) n+=spendable(p);
    return n;
}
int rowIndex(Obj* owner,Obj* it) {
    if (owner) for(int i=0;i<owner->invenSize;++i) if(owner->invenTable[i].object==it) return i;
    return -1;
}

// The quote is an inventory *view*. Contains no item copies or transferable
// game objects. Never run scripts or mutate an inventory while the view is active.
struct QuoteTable {
    Obj header;
    std::vector<Obj::InvenItem> contents;
    QuoteTable(Obj* original,const std::vector<Row>& goods):header(*original) {
        contents.reserve(goods.size()+1);
        for(const auto& r:goods) contents.push_back({r.it,r.qty});
        header.invenSize=header.invenMax=int(contents.size());
        header.invenTable=contents.empty()?nullptr:contents.data();
    }
    int value(int side,int n){
        if(n<=0)return 0;
        header.invenTable=contents.data();
        header.invenSize=header.invenMax=n;
        if(!side)return game::item_total_cost(&header);
        auto* saved=world::btable;
        world::btable=&header;
        int total=game::barter_compute_value(player(),contact());
        world::btable=saved;
        return total;
    }
    // Price in order. The engine rounds the whole deal, not each stack.
    // Adjacent differences ensure all displayed lines add up to that total.
    int annotate(int side,std::vector<Row>& goods){
        int running=0;
        for(int i=0;i<int(goods.size());++i){
            auto& row=goods[i];
            int each=0;
            if(row.qty>1){
                contents[i].count=1;
                each=value(side,i+1)-running;
                contents[i].count=row.qty;
            }
            int total=value(side,i+1);
            row.quoteStack=total-running;
            row.quoteEach=row.qty>1?each:row.quoteStack;
            running=total;
        }
        return running;
    }
    int addition(const Row& item,int count,int total){
        // Increase the existing entry instead of adding a second partial
        // ammo pack. Only the first pack of a stack can be incomplete.
        for(auto& slot:contents)if(slot.object==item.it){
            slot.count+=count;
            int price=value(1,int(contents.size()))-total;
            slot.count-=count;
            return price;
        }
        contents.push_back({item.it,count});
        int price=value(1,int(contents.size()))-total;
        contents.pop_back();
        return price;
    }
};
struct Offer {
    std::vector<Row> goods[2]; // from party and from merchant
    int cash=0, pc=0,npc=0;
    bool automatic=true,warning=false,capacity=false,changed=true,amount=false,typing=false;
    int amountSide=0,digits=0,allWeight=-1;
    bool giving=false;
    int maxPayment(int side) const {return side==0?funds():spendable(contact());}
    int leftValue() const {return pc+std::max(cash,0);}
    int rightValue() const {return npc-std::min(cash,0);}
    int delta() const {return leftValue()-rightValue();}
    bool empty() const {return !cash && goods[0].empty() && goods[1].empty();}
    void clear() {*this=Offer{};}
    void refresh() {warning=false;changed=true;}
    int reserved(int side,const Row& row) const {
        for (const Row& r:goods[side]) if (r.it==row.it && r.bag==row.bag && r.id==row.id) return r.qty;
        return 0;
    }
    bool valid() const {
        for (int side=0;side<2;++side)
            for(const auto& r:goods[side]) {
                if (side?r.bag!=contact():!isMember(r.bag)) return false;
                if (!r.valid() || !contains(r.bag,r.it,r.qty) || r.it->flags&(wornMask|1)) return false;
            }
        return true;
    }
    int weightAfter(Obj* p) const {
        int space=spare(p);
        for(const auto& r:goods[0]) if (r.bag==p) space+=r.weight*r.qty;
        for(const auto& r:goods[1]) space-=r.weight*r.qty;
        return space;
    }
    struct Rate {int id,pid,qty,base,each,all;};
    std::unordered_map<Obj*,Rate> rates;
    void priceStock(std::vector<Row>& stock){
        // Quotes stay local to this transaction. Reuse them on mouse movement,
        // but discard the cache on each change to the goods or payment.
        std::unique_ptr<QuoteTable> table;
        for(auto& row:stock){
            auto& rate=rates[row.it];
            if(rate.id!=row.id || rate.pid!=row.pid || rate.qty!=row.qty || rate.base!=row.price){
                if(!table)table=std::make_unique<QuoteTable>(world::btable,goods[1]);
                int each=table->addition(row,1,npc);
                rate={row.id,row.pid,row.qty,row.price,each,row.qty==1?each:table->addition(row,row.qty,npc)};
            }
            row.quoteEach=rate.each;
            row.quoteStack=rate.all;
        }
    }
    void quote() {
        if (!changed || !trading()) return;
        if(!valid()) {clear();ui.message(tr("Состав вещей изменился. Предложение сброшено","The items changed. Offer cleared"));}
        QuoteTable sell(world::ptable,goods[0]), buy(world::btable,goods[1]);
        pc=sell.annotate(0,goods[0]);
        npc=buy.annotate(1,goods[1]);
        rates.clear();
        cash=limit(automatic?npc-pc:cash,-spendable(contact()),funds());
        warning=changed=false;
        if (diagnostics) trace("quote "+statsPair(pc,npc)+" money="+num(cash)+" delta="+num(delta()));
    }
    bool deposit(int side,Row row,int count) {
        if (row.pid==moneyPid) {
            cash=limit(cash+(side?-count:count),-maxPayment(1),maxPayment(0));
            automatic=false;refresh();return true;
        }
        if (!row.valid() || count<1 || !contains(row.bag,row.it,count+reserved(side,row))) return false;
        for (Row& part:goods[side]) {
            if (part.it==row.it) {part.qty+=count;refresh();return true;}
            // The engine coalesces partly filled ammunition packs on arrival.
            // Mixing two sellers' partial magazines would lose ownership on a refusal.
            if (!side && part.bag!=row.bag && row.kind==ammo && row.pid==part.pid) {
                fo::Proto* proto=nullptr;
                if (util::GetProto(row.pid,&proto) &&
                    (part.it->item.charges!=proto->item.ammo.packSize || row.it->item.charges!=proto->item.ammo.packSize)) {
                    ui.message(tr("Продайте неполные пачки разных владельцев отдельно","Trade each owner's partial ammo packs separately"));return false;
                }
            }
        }
        row.qty=count;
        goods[side].push_back(row);refresh();return true;
    }
    void withdraw(int side,int i,int count) {
        auto& list=goods[side];
        if (unsigned(i)>=list.size() || count<1) return;
        list[i].qty-=count;
        if (list[i].qty<=0) list.erase(list.begin()+i);
        refresh();
    }
};
Offer offer;
int exchangePrice(const Row& row,int count){
    if(!trading() || !row.it || count<=0)return 0;
    if(bag.focus<2){
        if(count==1)return row.unitPrice();
        if(count==row.qty)return row.totalPrice();
        if(bag.focus==1){
            QuoteTable table(world::btable,offer.goods[1]);
            return table.addition(row,count,offer.npc);
        }
        auto partial=row;partial.qty=count;return partial.stackCost();
    }
    int side=bag.focus-2;
    QuoteTable table(side?world::btable:world::ptable,offer.goods[side]);
    for(auto it=table.contents.begin();it!=table.contents.end();++it)if(it->object==row.it){
        if(it->count>count)it->count-=count;
        else table.contents.erase(it);
        return (side?offer.npc:offer.pc)-table.value(side,int(table.contents.size()));
    }
    return 0;
}
void exchangeLists() {
    for (auto& list:bag.list) list.rows.clear();
    // Each pane owns its search. Only one open container ever supplies pane 1.
    if (trading() && bag.group) {
        for (auto* member:party()) bag.list[0].add(member);
    } else bag.list[0].add(bag.list[0].resolve(bag.who()));
    bag.list[1].add(bag.list[1].resolve(contact()));
    if (trading()) {
        offer.quote();
        for (int i=0;i<2;++i) {
            auto& v=bag.list[i].rows;
            for (Row& r:v) r.reserve(offer.reserved(i,r));
            v.erase(std::remove_if(v.begin(),v.end(),[](const Row& a) {
                return a.qty<=0 || a.pid==moneyPid;
            }),v.end());
            if(i==1)offer.priceStock(v);
            bag.list[i+2].rows=offer.goods[i];
            bag.list[i+2].select(bag.list[i+2].cursor,offerRows);
        }
    }
    bag.list[0].finish();bag.list[1].finish();
}
void fillPurse(std::vector<Row>& list,Obj* p,int& amount) {
    if (!p) return;
    for(int i=0;i<p->invenSize && amount>0;++i) {
        auto cell=p->invenTable[i];
        if (!cell.object || cell.object->protoId!=moneyPid || cell.object->flags&(1|wornMask)) continue;
        int n=std::min<int>(cell.count,amount);
        list.push_back(describe(p,cell.object,n));
        amount-=n;
    }
}

// All moves use the engine, including rollback. On a partial move Fallout
// assigns a new pointer to the remaining stack. Remember its table position,
// then unwind in reverse so that merged identical stacks return to each owner.
struct Deposit {
    Obj* table;
    Obj* from;
    int index,pid,units;
};
struct Checkout {
    std::vector<Deposit> moved;
    bool put(const Row& r,Obj* table) {
        if (!r.valid() || !contains(r.bag,r.it,r.qty) || r.it->flags&(1|wornMask)) return false;
        if (game::item_move_force(r.bag,table,r.it,r.qty)) return false;
        int i=rowIndex(table,r.it);
        if (i<0) return false;
        moved.push_back({table,r.bag,i,r.pid,r.qty});return true;
    }
    bool revert() {
        bool clean=true;
        for(auto i=moved.rbegin();i!=moved.rend();++i) {
            auto m=*i;
            if (m.index<0 || m.index>=m.table->invenSize) {clean=false;continue;}
            auto cell=m.table->invenTable[m.index];
            if (!cell.object || cell.object->protoId!=m.pid || cell.count<m.units ||
                game::item_move_force(m.table,m.from,cell.object,m.units)!=0) clean=false;
        }
        return clean && world::btable->invenSize==0 && world::ptable->invenSize==0;
    }
};
void returnReceipt(Obj* recipient,int amount) {
    if (recipient==player() || amount<=0) return;
    for(int i=recipient->invenSize-1;i>=0 && amount>0;--i) {
        auto stack=recipient->invenTable[i];
        if (!stack.object || stack.object->protoId!=moneyPid || (stack.object->flags&(wornMask|1))) continue;
        int n=std::min<int>(amount,stack.count);
        if (!game::item_move_force(recipient,player(),stack.object,n)) amount-=n;
    }
    if (amount) ui.message(tr("Часть выручки осталась у получателя","The recipient kept some of the proceeds"));
}
void completeDeal(bool accepted) {
    if (!trading() || inFight() || !exchangeAllowed(Screen::Trade)) return;
    if (offer.empty()) {ui.message(tr("Сначала выберите товары","Select items first"));return;}
    if (!offer.valid()) {offer.clear();ui.message(tr("Проверьте состав предложения","Check the items in the offer"));return;}
    int diff=offer.delta();
    if (diff<0) {ui.message(tr("Не хватает $","Short by $")+num(-diff));return;}
    auto* recipient=bag.receiver();
    if (offer.weightAfter(recipient)<0) {offer.capacity=true;return;}
    if (diff>0 && !accepted) {offer.warning=true;return;}
    offer.warning=false;
    auto sell=offer.goods[0], buy=offer.goods[1];
    int remainder=std::abs(offer.cash);
    if (offer.cash>0) {
        // party() puts the player first. Proceeds always go back to that player.
        for (Obj* m:party()) fillPurse(sell,m,remainder);
    } else fillPurse(buy,contact(),remainder);
    if (remainder || sell.empty()) {ui.message(tr("Денег уже недостаточно","The cash is no longer available"));offer.refresh();return;}
    Checkout sale;
    sale.moved.reserve(sell.size()+buy.size());
    bool ok=true;
    for(const auto& r:sell) if (!sale.put(r,world::ptable)) {ok=false;break;}
    if (ok) for(const auto& r:buy) if (!sale.put(r,world::btable)) {ok=false;break;}
    long pc=0,npc=0;
    if (ok) {
        quoting=true;
        sfall::RefitPrice(pc,npc);
        if (diagnostics) trace("checkout "+statsPair(pc,npc)+" receive="+num(bag.recipient));
        ok=pc==offer.leftValue() && npc==offer.rightValue() &&
            game::barter_attempt_transaction(recipient,world::ptable,contact(),world::btable)==0;
        quoting=false;
    }
    auto proceeds=-offer.cash;
    offer.clear();bag.fresh();bag.focus=0;
    if (ok) {
        returnReceipt(recipient,proceeds);
        ui.message(tr("Обмен на $","Traded $")+num(pc)+tr("   В отряде $","   Party cash $")+num(funds()));
        if (diagnostics) trace("dealt party="+num(funds())+" seller="+num(spendable(contact())));
    } else {
        bool back=sale.revert();
        if (diagnostics) trace(Str("barter refused ")+(back?"returned":"engine tables retained"));
        if (!back) {fallback();return;}
        ui.message(tr("Сделка отклонена. Вещи возвращены. Цена игры $","Trade declined. Items returned. Asking price $")+num(npc));
    }
}

Obj* lootSource() {return bag.list[1].resolve(contact());}
bool lootAvailable(){
    if(trading() || !exchangeAllowed(ui.kind))return false;
    auto* from=lootSource();
    auto* receiver=bag.who();
    if(!from || !receiver || receiver==from || receiver==contact())return false;
    if(!bag.list[1].rows.empty())return true;
    // An empty filtered list can still contain things for Take all.
    for(int i=0;i<from->invenSize;++i){
        auto cell=from->invenTable[i];
        auto* it=cell.object;
        if(it && !(it->flags&(1|wornMask)) && cell.count>0 && it->Type()==fo::OBJ_TYPE_ITEM)return true;
    }
    return false;
}
void collectAll() {
    if (trading() || !exchangeAllowed(ui.kind)) return;
    auto* from=lootSource();
    auto* receiver=bag.who();
    if (!from || !receiver || receiver==from || receiver==contact()) return;
    BagList all;
    all.add(from);
    if(all.rows.empty())return;
    int64_t weight=0;
    for(const auto& row:all.rows) weight+=int64_t(row.weight)*row.qty;
    if(weight>spare(receiver)) {
        offer.allWeight=int(std::min<int64_t>(INT_MAX,weight));offer.capacity=true;return;
    }
    int n=0,total=0;
    for (const auto& row:all.rows) {
        total+=row.qty;
        if(moveRow(row,receiver,row.qty)) n+=row.qty;
    }
    ui.message(tr("Взято ","Taken ")+num(n)+tr(" из "," of ")+num(total)+"   "+nameOf(receiver));
    if (diagnostics) trace("loot batch="+statsPair(n,total)+" spare="+num(spare(receiver)));
}
void addJunk() {
    if (!trading()) return;
    int n=0; BagList all;
    for(auto* p:party()) all.add(p);
    for(auto& r:all.rows) {
        if (!r.junk || r.protectedItem || heldBy(r.bag,r.it)) continue;
        int count=r.qty-offer.reserved(0,r);
        if (count>0 && offer.deposit(0,r,count)) n+=count;
    }
    ui.message(n?tr("В предложении ещё ","Still in offer ")+num(n)+tr(" шт."," pcs."):tr("Нет вещей с отметкой продажи","Nothing marked for sale"));
}
} // namespace refit
