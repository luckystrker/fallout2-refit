// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace refit {
void dismissExchangeModal();
void setBagOwner(int idx);
bool canPass(Obj* dst,const Row& item){
    if(!dst || !item.it || dst==item.bag || dst==contact() || inFight() || trading())return false;
    auto* from=item.bag;
    for(int i=0;from;++i,from=from->owner)if(i>12 || from==dst)return false;
    return true;
}
bool hasDestination(const Row& item){
    if(!item.it || item.locked)return false;
    for(auto* actor:party())if(canPass(actor,item))return true;
    return false;
}
// At a body or a container, the selected item can also be handed directly
// to any other party member. This never moves it via the active character.
void chooseDestination(int n,Event e){
    auto team=party();
    if(unsigned(n)>=team.size() || team[n]==contact())return;
    bool give=offer.giving,all=offer.allWeight>=0;
    Row item=bag.selected();
    dismissExchangeModal();
    if(trading()){bag.recipient=n;return;}
    if(!give){
        setBagOwner(n);
        if(all)collectAll();
        return;
    }
    Obj* to=team[n];
    if(!exchangeAllowed(ui.kind) || !item.valid() || !canPass(to,item))return;
    if(item.qty==1 || e.shift){
        if(moveRow(item,to,item.qty))ui.message(nameOf(to)+"   /   "+item.title+"   x"+num(item.qty));
        return;
    }
    bag.pending={Verb::TransferTo,n,to->id};
    bag.quantity=1;bag.numberInput=false;
}
bool sendSelection(const Row& r,int amount){
    auto team=party();
    int idx=bag.pending.n;
    if(unsigned(idx)>=team.size() || team[idx]->id!=bag.pending.pane || !canPass(team[idx],r)){
        ui.message("Состав отряда изменился. Выберите получателя заново");return false;
    }
    if(!moveRow(r,team[idx],amount))return false;
    ui.message(nameOf(team[idx])+"   /   "+r.title+"   x"+num(amount));
    return true;
}
void destinationPanel(){
    auto& c=canvas();
    auto team=party();
    int ht=std::min(496,126+29*int(team.size())), y=(invH-ht)/2;
    bool give=offer.giving,all=offer.allWeight>=0;
    Row r=bag.selected();
    c.body({350,y,416,ht});ui.header({368,y+15,380,30},give?"Передать":all?"Забрать всё":"Получатель");
    Str line=give?r.title+"   x"+num(r.qty):all?"Для всей добычи нужно "+num(offer.allWeight):
        trading() && !offer.empty()?"Свободно сейчас и после сделки":"Свободный вес в рюкзаке";
    c.text({371,y+47,373,24},line,sand,1,true);
    for(int i=0;i<int(team.size()) && i<12;++i) {
        auto* p=team[i];
        int available=spare(p);
        bool self=give && !canPass(p,r);
        bool fits=all?available>=offer.allWeight:!give || r.weight<=available;
        bool on=p!=contact() && !self && fits;
        int after=trading()?offer.weightAfter(p):available;
        Str desc=nameOf(p)+"    "+(self?"Владелец":"Свободно "+num(available));
        if(trading() && !offer.empty())desc+="  /  "+num(after);
        Str hint=self?"Уже у этого персонажа":!fits?"Не хватает места":
            give?(r.qty>1?"Выбрать количество. Shift передаёт всю стопку":"Передать предмет"):
            all?"Забрать всю добычу этим персонажем":"Выбрать и вернуться к списку";
        ui.keycap({371,y+71+i*29,374,27},{Verb::TransferTo,i},desc,hint,
            !give && i==(trading()?bag.recipient:bag.owner),on);
    }
    ui.push({431,y+ht-50,254,30},{Verb::Cancel},"Назад");
}
} // namespace refit
