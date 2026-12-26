// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace refit {
int exchangePrice(const Row& row,int count);
void Inventory::rebuild() {
    for (auto &items:list) items.rows.clear();
    if (group) {
        for (Obj* p:party()) list[0].add(p);
    } else list[0].add(list[0].resolve(who()));
    if (twoBags) list[1].add(receiver());
    list[0].finish();list[1].finish();
}
void refreshBody() {
    game::adjust_fid();
    auto* hand=game::intface_is_item_right_hand()?world::i_rhand:world::i_lhand;
    if(hand) game::inven_update_lighting(hand);
    ui.dirty=true;
}
// Wearing a stack would mark all identical objects as equipped. Split one
// off before asking the engine to apply visuals, armour and hand changes.
// A temporary equipment flag prevents immediate coalescing on reinsertion.
bool wieldSingle(Obj* who,Obj* item,bool right) {
    if(!contains(who,item) || heldBy(who,item))return false;
    bool split=contains(who,item,2);
    if(split){
        if(game::item_remove_mult(who,item,1))return false;
        int original=item->flags;
        item->flags|=fo::ObjectFlag::Worn;
        int result=game::item_add_force(who,item,1);
        item->flags=original;
        if(result){game::item_add_force(who,item,1);return false;}
    }
    if(game::inven_wield(who,item,right?1:0)==0)return true;
    if(split && !heldBy(who,item) && !game::item_remove_mult(who,item,1))game::item_add_force(who,item,1);
    return false;
}
bool wear(const Row& r,int index) {
    if (!r.valid() || !isMember(r.bag) || (inFight() && r.bag!=player()) || index<0 || index>2) return false;
    if (index==0 && r.kind!=armor) return false;
    if (r.bag!=world::inven_dude) {
        if (r.kind==weapon && !game::ai_can_use_weapon(r.bag,r.it,index==1?2:0)) {
            ui.message(tr("Спутник не может использовать оружие","Companion cannot use this weapon"));return false;
        }
        return wieldSingle(r.bag,r.it,index==1);
    }
    auto& slot=wornSlot(index);
    if (index==0) {
        Obj* prev=slot;
        if (game::item_remove_mult(r.bag,r.it,1)!=0) return false;
        slot=nullptr;
        if (prev && game::item_add_mult(r.bag,prev,1)!=0) {
            slot=prev;
            game::item_add_force(r.bag,r.it,1);
            return false;
        }
        game::adjust_ac(r.bag,prev,r.it);
        slot=r.it;
    } else {
        game::switch_hand(r.it,&slot,nullptr,0);
    }
    refreshBody();
    return slot==r.it;
}
bool takeOff(int index) {
    Obj* who=bag.who();
    if (index<0 || index>2 || !gear(who,index)) return false;
    if (inFight() && who!=player()) return false;
    if (who!=world::inven_dude) {
        if (index!=0) return game::inven_unwield(who,index==1?1:0)==0;
        Obj* old=gear(who,0);
        old->flags&=~fo::ObjectFlag::Worn;
        game::adjust_ac(who,old,nullptr);
        return true;
    }
    auto& slot=wornSlot(index);
    Obj* old=slot;
    if (!old) return false;
    slot=nullptr;
    if (game::item_add_mult(who,old,1)!=0) {slot=old;return false;}
    if(index==0) game::adjust_ac(who,old,nullptr);
    refreshBody();
    return true;
}
bool moveRow(const Row& r,Obj* to,int count) {
    if (!r.valid() || r.locked || !to || r.bag==to || r.it==to || !contains(r.bag,r.it,count)) return false;
    if (inFight()) {ui.message(tr("В бою обмен недоступен","Cannot transfer items in combat"));return false;}
    Obj* holder=r.bag;
    for(int i=0;i<12 && holder && holder->owner;++i)holder=holder->owner;
    // Check the final carrier, including a transfer into an open backpack.
    // A bag cannot become a descendant of itself.
    Obj* carrier=to;
    for(int i=0;carrier;++i){
        if(i>12 || carrier==r.it)return false;
        if(!carrier->owner)break;
        carrier=carrier->owner;
    }
    if (isMember(carrier) && holder!=carrier && int64_t(r.weight)*count>spare(carrier)) {
        ui.message(tr("Перегруз. Свободно: ","Too heavy. Free ")+num(spare(carrier)));
        return false;
    }
    if (game::item_move(r.bag,to,r.it,count)!=0) {
        ui.message(tr("Игра запретила перенос","The game blocked the transfer"));return false;
    }
    ui.message(tr("Перемещено: ","Moved ")+num(count)+"   "+r.title);
    return true;
}

bool reload(Obj* who,Obj* gun,Obj* pack) {
    if (!who || !gun || !pack || (inFight() && who!=player()))return false;
    if(!contains(who,gun) && gear(who,1)!=gun && gear(who,2)!=gun){
        ui.message(tr("Патроны и оружие должны быть у одного владельца","Ammo and weapon must be in the same pack"));return false;
    }
    if (game::item_get_type(gun)!=weapon || game::item_get_type(pack)!=ammo ||
        !contains(who,pack) || !(game::item_w_can_reload(gun,pack)&1)) return false;
    int pid=pack->protoId;
    if(gun->item.charges>=game::item_w_max_ammo(gun))return false;
    bool stored=contains(who,gun) && !heldBy(who,gun);
    if(stored && game::item_remove_mult(who,gun,1))return false;
    int before=gun->item.charges;
    int left=game::item_w_reload(gun,pack);
    bool loaded=left>=0 && gun->item.charges>before;
    if(loaded) {
        if(!left && !game::item_remove_mult(who,pack,1))game::obj_destroy(pack);
        rememberAmmo(gun,pid);
    }
    if(stored)game::item_add_force(who,gun,1);
    return loaded;
}
void unload(const Row& r) {
    if (!r.it || (inFight() && r.bag!=player()) || r.kind!=weapon || !game::item_w_can_unload(r.it)) return;
    bool stored=bag.equip<0;
    if (stored && (!r.valid() || game::item_remove_mult(r.bag,r.it,1))) return;
    for (int i=0;i<100 && r.it->item.charges>0;i++) {
        int before=r.it->item.charges;
        Obj* pack=game::item_w_unload(r.it);
        if (!pack) break;
        fo::BoundRect rect;
        game::obj_disconnect(pack,&rect);
        game::item_add_force(r.bag,pack,1);
        if (before==r.it->item.charges) break;
    }
    if(stored) game::item_add_force(r.bag,r.it,1);
}
void useThing(const Row& r) {
    if (bag.equip>=0) {
        if (takeOff(bag.equip)) bag.fresh();
        return;
    }
    if (!r.valid()) return;
    if (r.pid==moneyPid) {
        ui.message(tr("Деньги отряда   $","Party cash   $")+num(partyMoney()));
        return;
    }
    if (r.kind==container) {
        if (bag.group || bag.focus!=0) {ui.message(tr("Сначала выберите владельца","Choose an owner first"));return;}
        if (bag.list[0].path.size()>=9) return;
        bag.list[0].path.push_back({r.id,r.pid});
        bag.list[0].clearFilters();
        return;
    }
    if (!isMember(r.bag)) {ui.message(tr("Сначала переложите в рюкзак","Move it to your pack first"));return;}
    if (inFight() && r.bag!=player()) {ui.message(tr("Сейчас ход другого персонажа","Another character is taking a turn"));return;}
    if (r.kind==armor || r.kind==weapon) {
        if (wear(r,r.kind==armor?0:bag.hand)) ui.message(tr("Экипировано   ","Equipped   ")+r.title);
        return;
    }
    if (r.kind==ammo) {
        ui.message(reload(r.bag,gear(r.bag,bag.hand),r.it)?tr("Оружие перезаряжено","Weapon reloaded"):tr("Проверьте тип патронов и руку","Check ammo type and hand"));
        return;
    }
    Obj* p=r.bag;
    int used=0;
    if (r.kind==drug) {
        // Consult the same script veto as sfall before consuming a dose.
        // A robot or an invalid target can return -1, not merely zero.
#ifdef REFIT_PREVIEW
        long applied=game::item_d_take_drug(p,r.it);
#else
        long applied=::game::Items::item_d_take_drug(p,r.it);
#endif
        if (applied<=0) {ui.message(tr("Нельзя применить","Cannot use"));return;}
        if (game::item_remove_mult(p,r.it,1)!=0) return;
        used=1;
    } else if (game::obj_action_can_use(r.it)) {
        if (game::item_remove_mult(p,r.it,1)!=0) return;
        used=game::protinst_use_item(p,r.it);
        if (used!=1) game::item_add_force(p,r.it,1);
    } else {ui.message(tr("Выберите предмет для руки или цель в мире","Select a hand or choose a target in the world"));return;}
    if (used==1) {
        game::obj_connect(r.it,player()->tile,player()->elevation,nullptr);
        game::obj_destroy(r.it);
        ui.message(tr("Использовано   ","Used   ")+r.title);
    }
}

void chooseMember(bool to,int dir) {
    int count=int(party().size());
    if (count<2) {ui.message(tr("Нет спутников рядом","No companions nearby"));return;}
    auto& n=to?bag.recipient:bag.owner;
    for(int i=0;i<count;i++){
        n=(n+count+dir)%count;
        if(!to || person(n)!=bag.sourceMember())break;
    }
    if(!to) {
        bag.group=false;
        bag.list[0].path.clear();bag.list[0].reset();
        if (bag.owner==bag.recipient) bag.recipient=(bag.owner+1)%count;
    }
    bag.list[1].reset();bag.focus=0;bag.fresh();
}
void mark(const Row& r,Verb cmd) {
    if (!r.it) return;
    if (cmd==Verb::Pin) {flip('F',r.pid);return;}
    if (r.protectedItem) {ui.message(tr("Вещь защищена от массовой продажи","Sell Junk skips this item"));return;}
    if(cmd==Verb::MarkType) flip('J',r.pid);
    else if (pref('J',r.pid)) ui.message(tr("Снимите пометку со всего типа","Clear the mark on the whole type first"));
    else if(r.id) {
        setPref('i',r.id,r.junk?0:r.id);setPref('j',r.id,r.junk?0:r.pid);
    }else ui.message(tr("У предмета нет отдельного номера. Доступна отметка типа","No individual ID. Mark the item type instead"));
}
Row draggedItem(Act src) {
    if(src.v==Verb::Select && unsigned(src.pane)<2){
        auto& rows=bag.list[src.pane].rows;
        if(unsigned(src.n)<rows.size())return rows[src.n];
    }else if(src.v==Verb::Gear)return describe(bag.who(),gear(bag.who(),src.n));
    return {};
}
void drawItemModal() {
    Row r=bag.selected();
    auto& c=canvas();
    if (ui.dragging && !bag.modal()) {
        Row source=draggedItem(ui.pressed);
        if(source.it){
            if(ui.kind==Screen::Inventory)SlotPicker{}.draw(source,true);
            itemIcon(source,{ui.mx-36,ui.my-23,72,46});
        }
    }
    if (!bag.modal()) return;
    ui.areas.clear();
    ui.add({0,0,c.w,c.h},{Verb::Cancel});
    if (bag.picker) {
        auto v=party();
        int total=std::min(12,int(v.size())), ht=total*30+105, top=c.h/2-ht/2,x=c.w/2-190;
        c.body({x,top,380,ht});
        ui.header({x+19,top+16,342,29},bag.twoBags?tr("Второй рюкзак","Second pack"):tr("Получатель","Recipient"));
        for(int i=0;i<total;i++) {
            int free=spare(v[i]);
            ui.keycap({x+21,top+50+i*30,338,28},{Verb::TransferTo,i},nameOf(v[i])+tr("   свободно ","   free ")+num(free),
                v[i]==bag.sourceMember()?tr("Сейчас выбран владелец","Current owner"):tr("Поменять получателя","Change recipient"),v[i]==(bag.twoBags?bag.receiver():bag.outgoing()),v[i]!=bag.sourceMember());
        }
        ui.push({x+99,top+ht-49,182,28},{Verb::Cancel},tr("Назад","Back"));return;
    }
    if (!r.it) {bag.resetModal();ui.dirty=true;return;}
    if(bag.bind){
        if(!canBindItem(r)){bag.resetModal();ui.dirty=true;return;}
        SlotPicker{}.draw(r,false);return;
    }
    if (bag.details) {
        int x=c.w/2-237,y=c.h/2-163;
        c.body({x,y,474,326});ui.header({x+24,y+18,426,29},r.title);
        c.glass({x+19,y+52,436,210});
        itemIcon(r,{x+34,y+71,401,58},130);
        auto desc=protoName(r.pid,1);
        auto words=wrap(desc,391);
        int height=fontHeight()+2, max=std::max(0,int(words.size())-102/height);
        bag.detailOffset=limit(bag.detailOffset,0,max);
        c.paragraph({x+41,y+138,391,102},desc.empty()?tr("Дополнительного описания нет","No further description"):desc,soft,bag.detailOffset);
        ui.add({x+19,y+52,436,210},{Verb::Scroll},tr("Колесо прокручивает описание","Use the wheel to scroll the description"));
        ui.keycap({x+33,y+270,68,28},{Verb::Prev},"<",tr("Раньше","Previous"),false,bag.detailOffset>0);
        ui.keycap({x+105,y+270,68,28},{Verb::Next},">",tr("Дальше","Next"),false,bag.detailOffset<max);
        ui.push({x+278,y+270,166,28},{Verb::Cancel},tr("Готово","Done"));return;
    }
    if (bag.popup) {
        const bool carried=isMember(r.bag),equipped=bag.equip>=0,active=!inFight() || r.bag==player();
        const bool cash=r.pid==moneyPid;
        const bool usable=equipped || (!cash && (carried || r.kind==container));
        const bool transfer=!equipped && (party().size()>1 || !carried);
        const bool sale=!r.protectedItem && !equipped;
        const bool shortcut=canBindItem(r);
        const bool firearm=carried && r.kind==weapon && game::item_w_max_ammo(r.it)>0;
        const bool drop=carried && !cash && !equipped;
        const bool amount=cash && transfer && r.qty>1;
        const int count=3+usable+transfer+amount+sale+(sale && r.id)+shortcut+firearm+drop;
        int height=33+count*30;
        int x=limit(bag.popupX,5,c.w-278),y=limit(bag.popupY,5,c.h-height-5),i=0;
        c.body({x,y,273,height});
        auto menu=[&](Verb v,Str s,int icon,bool enabled=true,Str msg=""){
            if(!enabled && (msg.empty() || inFight()))msg=tr("В бою действие недоступно","Unavailable in combat");
            ui.action({x+20,y+17+(i++)*30,232,29},{v},s,icon,msg,enabled);
        };
        if(usable)menu(Verb::ItemUse,defaultVerb(r),265,active);
        if(transfer)menu(Verb::Transfer,giveLabel(),257,!inFight());
        if(amount)menu(Verb::Quantity,tr("Сумма...","Amount..."),257,!inFight(),tr("Выбрать сумму для передачи","Choose how much to give"));
        menu(Verb::Pin,r.fav?tr("Убрать из избранного","Remove from favorites"):tr("В избранное","Add to favorites"),83);
        if(sale){
            if(r.id)menu(Verb::Mark,r.junk?tr("Снять отметку","Unmark"):tr("Отметить на продажу","Mark for sale"),84,true,tr("Пометить одну стопку","Mark one stack for sale"));
            menu(Verb::MarkType,pref('J',r.pid)?tr("Снять со всего типа","Unmark this type"):tr("Отметить весь тип","Mark this type"),261,true,tr("Для всех предметов этого типа","For all items of this type"));
        }
        if(shortcut)menu(Verb::Shortcut,tr("Быстрый слот","Quick slot"),304);
        if(firearm)menu(Verb::Unload,tr("Разрядить","Unload"),302,active && game::item_w_can_unload(r.it),tr("Для оружия со съёмными боеприпасами","Requires removable ammunition"));
        if(drop)menu(Verb::Drop,tr("Выбросить","Drop"),255,!inFight());
        menu(Verb::Inspect,tr("Описание","Description"),259);
        menu(Verb::Cancel,tr("Закрыть","Close"),253);
    } else {
        Rect m{c.w/2-207,c.h/2-94,414,188};
        int x=m.x,y=m.y;
        c.body(m);
        c.glass({x+16,y+16,382,75});
        {
            Obj* target=ui.kind==Screen::Inventory?bag.outgoing():(bag.focus==1?bag.who():world::target_stack[0]);
            if(bag.pending.v==Verb::TransferTo)target=person(bag.pending.n);
            bool cash=ui.kind==Screen::Inventory && r.pid==moneyPid && target && target!=r.bag;
            Str heading=cash?tr("Кому   /   ","To   /   ")+nameOf(target):r.title;
            c.text({x+38,y+31,338,18},heading,green,1);
            int mass=r.weight*bag.quantity;
            bool show=!trading() && target && isMember(target) && bag.pending.v!=Verb::Drop;
            Str detail=num(bag.quantity)+tr(" из "," of ")+num(r.qty);
            if(cash){
                detail=tr("Останется  $","Left  $")+num(r.qty-bag.quantity);
                if(!r.bag->owner && !target->owner){
                    int64_t after=int64_t(game::item_caps_total(target))+bag.quantity;
                    if(after<=INT_MAX)detail+=tr("     У получателя  $","     They will have  $")+num(int(after));
                }
            }
            if(mass)detail+=tr("    Вес ","    Weight ")+num(mass);
            if(trading())detail+=tr("    Итого $","    Total $")+num(exchangePrice(r,bag.quantity));
            else if(show && mass)detail+=tr("    Остаток ","    Free after ")+num(spare(target)-mass);
            c.text({x+32,y+51,348,20},detail,show && spare(target)<mass?amber:soft,1,true);
            ui.keycap({x+23,y+97,70,29},{Verb::Minimum},tr("Мин.","Min."));
            ui.keycap({x+96,y+97,42,29},{Verb::Minus},"-");
            c.slit({x+143,y+97,128,29});
            c.text({x+143,y+97,128,29},num(bag.quantity),green,1);
            ui.keycap({x+276,y+97,42,29},{Verb::Plus},"+");
            ui.keycap({x+321,y+97,70,29},{Verb::Maximum},tr("Все","All"));
            ui.push({x+27,y+136,174,28},{Verb::Confirm},bag.pending.v==Verb::Drop?tr("Выбросить","Drop"):(ui.kind==Screen::Trade?tr("Готово","Done"):tr("Перенести","Move")));
        }
        ui.push({x+216,y+136,173,28},{Verb::Cancel},tr("Отмена","Cancel"));
    }
}
void submitMove(Act command,int count) {
    Row r=bag.selected();
    if (!r.valid() || count<1 || count>r.qty) return;
    if (command.v==Verb::Drop) {
        if (inFight() || !isMember(r.bag) || r.pid==moneyPid) return;
        int index=0;
        while(index<r.bag->invenSize && r.bag->invenTable[index].object!=r.it)++index;
        for(int i=0;i<count && index<r.bag->invenSize;++i) {
            auto cell=r.bag->invenTable[index];
            auto* obj=cell.object;
            if(!obj || obj->protoId!=r.pid || (obj->flags&wornMask) || cell.count!=r.qty-i)break;
            int old=quantityOf(r.bag,r.pid);
            game::obj_drop(r.bag,obj);
            if (quantityOf(r.bag,r.pid)>=old) break;
        }
    } else {
        Obj* target=bag.outgoing();
        if (target==r.bag) {ui.message(tr("Выберите другого получателя","Choose another recipient"));return;}
        moveRow(r,target,count);
    }
}
void requestMove(Act a,Event e) {
    auto r=bag.selected();
    if (!r.valid()) return;
    if ((e.ctrl && r.qty>1) || a.v==Verb::Drop) {bag.quantity=e.shift?r.qty:1;bag.pending=a;return;}
    submitMove(a,e.shift?r.qty:1);
}
void itemScroll(Act hit,int amount) {
    if(bag.quantity) {bag.quantity=limit(bag.quantity+amount,1,bag.selected().qty);return;}
    if(bag.details) {bag.detailOffset=std::max(0,bag.detailOffset+amount);return;}
    if(bag.popup || bag.bind || bag.picker) return;
    if (hit.v==Verb::Inspect) {bag.detailOffset=limit(bag.detailOffset+amount,0,bag.detailLimit);return;}
    int pane=hit.v==Verb::Select || hit.v==Verb::Scroll || hit.v==Verb::ScrollTrack?hit.pane:bag.focus;
    auto& list=bag.list[pane];
    int count=listRows;
    list.start=limit(list.start+amount,0,int(list.rows.size())-count);
    list.select(limit(list.cursor+amount,list.start,list.start+count-1),count);
    bag.focus=pane;bag.fresh();
}
void itemClick(Act a,Event e,bool twice) {
    auto& list=bag.list[a.pane];
    int dir=e.code==1?-1:1;
    auto n=a.n;
    if(a.v==Verb::Transfer || a.v==Verb::ItemUse){
        auto item=bag.selected();
        if(twice && (item.bag!=bag.buttonOwner || item.pid!=bag.buttonPid))return;
        bag.buttonOwner=item.bag;bag.buttonPid=item.pid;
    }
    if (a.v!=Verb::Find && a.v!=Verb::Language) bag.edit=-1;
    if (a.v!=Verb::More) bag.popup=false;
    if (a.v!=Verb::None && a.v!=Verb::Scroll) clickSound();
    switch(a.v) {
    case Verb::Back:
        if (!list.path.empty()) list.path.pop_back();
        list.clearFilters();break;
    case Verb::Select:
        if (unsigned(n)>=list.rows.size()) return;
        bag.fresh();bag.focus=a.pane;list.select(n);
        if (e.code==1) {
            bag.popup=true;bag.popupX=e.x;bag.popupY=e.y;
        } else if(twice || e.ctrl || e.shift) {
            if (twice && !e.ctrl && !e.shift && !bag.twoBags && (bag.receiver()==bag.who() || bag.selected().kind==container)) useThing(bag.selected());
            else requestMove({Verb::Transfer},e);
        }
        break;
    case Verb::Find:case Verb::Language:
        if(a.v==Verb::Language){
            if(bag.edit!=a.pane)ui.editor.focus(list.query);
            ui.english=!ui.english;
        }else ui.editor.point(list.query,a.pane,e.x,bag.edit==a.pane,e.shift);
        bag.edit=a.pane;bag.focus=a.pane;bag.fresh();break;
    case Verb::Clear:
        if (n) list.clearFilters();else list.query.clear();
        list.reset();bag.focus=a.pane;bag.fresh();break;
    case Verb::Filter:list.cat=n;list.reset();bag.focus=a.pane;bag.fresh();break;
    case Verb::Sort:list.order=(list.order+6+dir)%6;list.save();list.reset();break;
    case Verb::Direction:list.reverse=!list.reverse;list.save();list.reset();break;
    case Verb::Show:list.show=(list.show+3+dir)%3;list.reset();break;
    case Verb::Compact:bag.drawer=!bag.drawer;break;
    case Verb::Source:chooseMember(false,n*dir);break;
    case Verb::Other:
        if(e.code==1)chooseMember(true,-1);else bag.picker=true;
        break;
    case Verb::TransferTo:
        bag.recipient=n;bag.focus=0;bag.list[1].reset();bag.fresh();break;
    case Verb::Group:
        bag.group=!bag.group;bag.twoBags=false;
        if(!bag.group && bag.owner==bag.recipient && party().size()>1)chooseMember(true,1);
        bag.list[0].reset();bag.list[0].path.clear();bag.focus=0;bag.fresh();break;
    case Verb::Display:
        if (party().size()<2) {ui.message(tr("Сейчас в отряде только герой","You are traveling alone"));return;}
        bag.twoBags=!bag.twoBags;bag.group=false;
        if(bag.owner==bag.recipient)chooseMember(true,1);
        if(bag.twoBags)bag.drawer=false;
        bag.focus=0;bag.fresh();break;
    case Verb::Gear:
        if(n>0 && n<=2)bag.hand=n;
        if (!gear(bag.who(),n)) return;
        bag.fresh();bag.equip=n;
        if (e.code==1){bag.popup=true;bag.popupX=e.x;bag.popupY=e.y;}
        else if(twice && takeOff(n))bag.fresh();
        break;
    case Verb::Hand:bag.hand=3-bag.hand;break;
    case Verb::Quantity:
        if(!inFight() && bag.selected().qty>1 && bag.outgoing()!=bag.selected().bag){
            e.ctrl=true;e.shift=false;requestMove({Verb::Transfer},e);
        }
        break;
    case Verb::Transfer:case Verb::Drop:requestMove(a,e);break;
    case Verb::Unload:unload(bag.selected());break;
    case Verb::ItemUse:useThing(bag.selected());break;
    case Verb::Mark:case Verb::MarkType:case Verb::Pin:mark(bag.selected(),a.v);break;
    case Verb::Shortcut:if(n)bindSlot(n-1,e.code!=0);else bag.bind=canBindItem(bag.selected());break;
    case Verb::More:bag.popup=true;bag.popupX=e.x-180;bag.popupY=e.y-248;break;
    case Verb::Inspect:bag.details=bag.selected().it!=nullptr;bag.detailOffset=0;break;
    case Verb::Prev:case Verb::Next:bag.detailOffset=std::max(0,bag.detailOffset+(a.v==Verb::Next?1:-1));break;
    case Verb::Minimum:bag.quantity=1;break;
    case Verb::Maximum:bag.quantity=bag.selected().qty;break;
    case Verb::Minus:case Verb::Plus:
        bag.quantity=limit(bag.quantity+(a.v==Verb::Plus?1:-1)*(e.shift?10:1),1,bag.selected().qty);break;
    case Verb::Confirm:submitMove(bag.pending,bag.quantity);bag.resetModal();break;
    case Verb::Cancel:bag.resetModal();break;
    default: break;
    }
}
void itemDrag(Act src,Act dst,Event e) {
    if(ui.kind==Screen::Inventory && (src.v==Verb::Select || src.v==Verb::Gear)){
        // A single fast gesture can reach the strip before the next repaint.
        int slot=dst.v==Verb::Shortcut?dst.n-1:SlotPicker{}.at(e.x,e.y,true);
        if(slot>=0 && slot<10 && canBindItem(draggedItem(src))){
            if(src.v==Verb::Select){
                bag.fresh();bag.focus=src.pane;bag.list[bag.focus].select(src.n);
            }else{bag.fresh();bag.equip=src.n;}
            bindSlot(slot);return;
        }
    }
    if(src.v==Verb::Gear && dst.v==Verb::Gear && src.n>0 && dst.n>0 && src.n!=dst.n &&
        bag.who()==world::inven_dude && gear(bag.who(),src.n)) {
        auto &from=wornSlot(src.n),&to=wornSlot(dst.n);
        game::switch_hand(from,&to,&from,0);refreshBody();bag.fresh();
        bag.hand=dst.n;
        if(gear(bag.who(),dst.n))bag.equip=dst.n;
        return;
    }
    if (src.v==Verb::Gear && (dst.v==Verb::Select || dst.v==Verb::Scroll)) {
        if (takeOff(src.n)) bag.fresh();
        return;
    }
    if(src.v!=Verb::Select || unsigned(src.n)>=bag.list[src.pane].rows.size()) return;
    bag.focus=src.pane;bag.list[src.pane].select(src.n);bag.fresh();
    auto r=bag.selected();
    if (!r.valid() || (inFight() && r.bag!=player())) return;
    if(dst.v==Verb::Shortcut) {bag.bind=canBindItem(r);return;}
    if (dst.v==Verb::Gear) {
        if(r.bag!=bag.who()) {ui.message(tr("Сначала передайте предмет владельцу слота","Give the item to the slot owner first"));return;}
        if (r.kind==ammo) reload(r.bag,gear(r.bag,dst.n),r.it);
        else if(wear(r,dst.n)){
            if(dst.n>0)bag.hand=dst.n;
            if(gear(bag.who(),dst.n))bag.equip=dst.n;
        }
    } else if (dst.v==Verb::Other || dst.v==Verb::Transfer || ((dst.v==Verb::Select || dst.v==Verb::Scroll) && src.pane!=dst.pane)) {
        requestMove({Verb::Transfer},e);
    } else if (dst.v==Verb::Select && unsigned(dst.n)<bag.list[dst.pane].rows.size()) {
        auto& target=bag.list[dst.pane].rows[dst.n];
        if (!target.valid() || target.it==r.it) return;
        if (target.kind==container) moveRow(r,target.it,e.shift?r.qty:1);
        if (target.kind==weapon && r.kind==ammo) reload(r.bag,target.it,r.it);
    }
}
void itemKey(Event e) {
    int k=e.code;
    ui.dirty=true;
    if (k==DIK_ESCAPE) {
        if (bag.modal()) bag.resetModal();
        else if (bag.edit>=0) bag.edit=-1;
        else if(bag.drawer)bag.drawer=false;
        else if(!bag.list[0].path.empty()) itemClick({Verb::Back},e,false);
        else closeScreen();
        return;
    }
    if (bag.quantity) {
        if (k==DIK_RETURN) itemClick({Verb::Confirm},e,false);
        else if (k==DIK_BACK) bag.quantity=std::max(1,bag.quantity/10);
        else if (k>=2 && k<=11) {
            bag.quantity=int(std::clamp<int64_t>((bag.numberInput?int64_t(bag.quantity)*10:0)+(k-1)%10,1,std::max(1,bag.selected().qty)));
            bag.numberInput=true;
        }
        return;
    }
    if (bag.details && (k==DIK_UP || k==DIK_DOWN)) itemScroll({},k==DIK_UP?-1:1);
    if (bag.popup || bag.picker || bag.details) return;
    if (bag.bind) {
        auto cmd=keys.find(chord(k,e.ctrl,e.shift,e.alt));
        if(cmd>=Slot1 && cmd<=Slot10)bindSlot(cmd-Slot1);
        else if(k>=DIK_1 && k<=DIK_0 && !e.ctrl && !e.shift && !e.alt)bindSlot(k-DIK_1);
        return;
    }
    if (bag.edit>=0) {
        auto& edit=bag.list[bag.edit];
        if (k==DIK_TAB) ui.english=!ui.english;
        else if (k==DIK_RETURN) bag.edit=-1;
        else if (ui.editor.key(edit.query,e,ui.english)) edit.reset();
        return;
    }
    auto& list=bag.list[bag.focus];
    if(k==DIK_F && e.ctrl) {bag.edit=bag.focus;ui.editor.focus(list.query,true);bag.fresh();}
    else if(k>=2 && k<=8) {list.cat=k-2;list.reset();bag.fresh();}
    else if(k==DIK_HOME || k==DIK_END) {list.select(k==DIK_HOME?0:int(list.rows.size())-1);bag.fresh();}
    else if(k==DIK_SPACE && bag.compact()) bag.drawer=!bag.drawer;
    else if(k==DIK_RETURN) useThing(bag.selected());
    else if(k==DIK_UP || k==DIK_LBRACKET) {list.select(list.cursor-1);bag.fresh();}
    else if(k==DIK_DOWN || k==DIK_RBRACKET) {list.select(list.cursor+1);bag.fresh();}
    else if(k==DIK_NEXT || k==DIK_PRIOR) itemScroll({},k==DIK_NEXT?listRows:-listRows);
}
} // namespace refit
