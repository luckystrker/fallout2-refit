// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

namespace refit {
bool trading();
constexpr int invW=1116,invH=532;
constexpr Rect leftColumn={18,17,268,447};
constexpr Rect mainColumn={294,17,460,447};
constexpr Rect rightColumn={762,17,336,447};

void inventoryBackdrop(Canvas& c) {
    c.reset(invW,invH);
    c.body({0,0,invW,invH});
    c.metal(leftColumn);
    c.metal(mainColumn);
    c.metal(rightColumn);
    c.metal({18,469,1080,47});
    c.glass({27,55,250,160});
    c.glass({770,55,320,292});
    c.glass({302,139,444,317});
    for(int x:{286,754}) {
        c.part(114,{160,158,7,142},{x,47,7,390},false,true);
        c.screw(x-3,22);c.screw(x-3,445);
    }
}
void selector(Rect rect,int index,Verb action,const Str& title) {
    if(party().size()<2){ui.header(rect,title);return;}
    ui.keycap({rect.x,rect.y,30,rect.h},{action,-1},"<",tr("Предыдущий персонаж","Previous character"));
    ui.header({rect.x+32,rect.y,rect.w-64,rect.h},title);
    ui.keycap({rect.right()-30,rect.y,30,rect.h},{action,1},">",tr("Следующий персонаж","Next character"));
    ui.add({rect.x+32,rect.y,rect.w-64,rect.h},{action,1},tr("Переключить персонажа","Switch character"));
}
void listControls(Rect r,int pane) {
    BagList& list=bag.list[pane];
    ui.search({r.x,r.y,r.w,25},pane,list.query,bag.edit==pane);
    bool narrow=r.w<410;
    int x=r.x;
    int widths[]={42,66,55,69,69,70,55};
    for(int i=0;i<7;++i) {
        int bw=(i==6?r.right()-x:(narrow?r.w/7:widths[i]));
        Str t=categories[i];
        if(narrow && i) {const char* shortNames[]={tr("Все","All"),tr("Оруж.","Arms"),tr("Броня","Armor"),tr("Боепр.","Ammo"),tr("Леч.","Meds"),tr("Квест","Quest"),tr("Разн.","Misc")};t=shortNames[i];}
        ui.keycap({x,r.y+28,bw-1,24},{Verb::Filter,i,pane},t,num(i+1)+"  "+categories[i],i==list.cat);
        x+=bw;
    }
    int half=(r.w-36)/2;
    ui.keycap({r.x,r.y+55,half,24},{Verb::Sort,0,pane},sortNames[list.order],tr("Сортировка. ПКМ в обратном порядке","Change sort order. Right-click to go back"));
    ui.keycap({r.x+half+2,r.y+55,32,24},{Verb::Direction,0,pane},list.reverse?"-":"+",tr("Обратить порядок строк","Reverse list order"));
    ui.keycap({r.x+half+36,r.y+55,r.w-half-36,24},{Verb::Show,0,pane},extraNames[list.show],tr("Все, избранное или на продажу","All items, favorites or items for sale"),list.show!=0);
}

void listRowsView(Rect r,int pane,int rows=listRows,bool showOwner=false) {
    auto& c=canvas();
    auto& list=bag.list[pane];
    bool slim=r.w<300;
    bool scrolling=int(list.rows.size())>rows;
    int x=r.x+16,w=r.w-32-(scrolling?9:0);
    bool priced=!slim && trading();
    int iconWidth=slim?34:priced?42:52;
    int y=r.y+15;
    int margin=slim || priced?68:89;
    int col=priced?55:0;
    int each=(r.h-47)/rows;
    int left=x+iconWidth;
    int right=x+w;
    ui.add(r,{Verb::Scroll,0,pane},scrolling?tr("Колесо прокручивает список","Use the wheel to scroll the list"):"");
    Str count=num(int(list.rows.size()));
    if(scrolling && !slim)count=num(list.start+1)+"-"+num(list.start+rows)+" / "+count;
    c.text({x+4,y,w-margin-8-col,15},tr("ПОЗИЦИЙ  ","STACKS  ")+count,sand);
    if(priced)c.text({right-margin-col,y,col-3,15},tr("$/ШТ.","$/EA"),sand,2);
    c.text({right-margin-1,y,margin/2,15},tr("ШТ.","QTY"),sand,2);
    c.text({right-margin/2,y,margin/2-3,15},tr("ВЕС","WT"),sand,2);
    y+=17;
    c.fill({x,y,w,1},87);
    if (list.rows.empty()) {
        c.text({x+3,y+31,w-6,22},list.query.empty() && !list.cat && !list.show?tr("Здесь пусто","Empty"):tr("Нет совпадений","No matches"),olive,1);
        if (!list.query.empty() || list.cat || list.show)
            ui.keycap({x+8,y+64,w-16,24},{Verb::Clear,1,pane},tr("Сбросить фильтры","Reset filters"));
    }
    for (int j=0;j<rows && list.start+j<int(list.rows.size());++j) {
        int idx=list.start+j;
        auto& a=list.rows[idx];
        Rect rr{x,y+2+j*each,w,each-1};
        Act act={Verb::Select,idx,pane};
        bool active=(bag.focus==pane && idx==list.cursor && bag.equip<0);
        bool hover=ui.over==act && !bag.popup;
        if (active || hover) {
            c.fill(rr,active?94:95);
            c.rim(rr,active?218:88,active?219:88);
            c.fill({rr.x,rr.y,3,rr.h},active?green:olive);
        } else c.line(x+4,rr.bottom(),right-3,rr.bottom(),15,true);
        itemIcon(a,{x+4,rr.y+1,iconWidth-8,rr.h-2});
        int extra=a.fav||a.junk?13:0;
        if (extra) c.text({left-2,rr.y,13,rr.h},a.fav?"*":"$",a.fav?57:amber);
        Str name=a.title;
        if (showOwner) name+="   / "+nameOf(a.bag);
        int freeWidth=right-margin-col-left-extra-3;
        if(priced)c.text({right-margin-col,rr.y,col-3,rr.h},"$"+num(a.unitPrice()),active?green:sand,2);
        stockName({left+extra,rr.y,freeWidth,rr.h},name,active?green:soft);
        c.text({right-margin,rr.y,margin/2-1,rr.h},num(a.qty),active?green:cream,2);
        c.text({right-margin/2,rr.y,margin/2-3,rr.h},num(a.weight*a.qty),active?green:olive,2);
        Str hint=name;
        if(a.pid==moneyPid)hint+="   /   $"+num(a.qty);
        else if(priced)hint+=tr("    Цена $","    Price $")+num(a.unitPrice())+
            (a.qty>1?tr("   Стопка $","   Stack $")+num(a.totalPrice()):"");
        else {
            hint+=a.weight?tr("   /   Вес за шт. ","   /   Weight each ")+num(a.weight):Str(tr("   /   Без веса","   /   Weightless"));
            hint+=tr("   /   Цена $","   /   Value $")+num(a.unitPrice());
        }
        ui.add(rr,act,hint);
    }
    if(scrolling)stockRail({right,y+2,11,each*rows-1},pane,rows);
}
void gauge(Rect r,int amount,int maxValue,Byte col=green) {
    auto& c=canvas();
    c.slit(r);
    int width=r.w-12;
    int filled=limit(amount,0,maxValue)*width/std::max(1,maxValue);
    for(int x=0;x+4<=width;x+=6) c.fill({r.x+6+x,r.y+4,4,r.h-8},x<filled?col:75);
}
void drawGear(int slot,Rect window,Obj* owner) {
    auto& c=canvas();
    Row row=describe(owner,gear(owner,slot));
    auto selected=bag.selected();
    Act a{Verb::Gear,slot};
    c.socket(window);
    auto inside=window.inner(9);
    if(ui.dragging && ui.pressed.v==Verb::Select) {
        auto& rows=bag.list[ui.pressed.pane].rows;
        if(unsigned(ui.pressed.n)<rows.size())selected=rows[ui.pressed.n];
    }
    bool fits=selected.it && selected.bag==owner && (!inFight() || owner==player()) &&
        (slot==0?selected.kind==armor:(selected.kind==ammo?row.kind==weapon && (game::item_w_can_reload(row.it,selected.it)&1):
        (owner==player() || selected.kind!=weapon || game::ai_can_use_weapon(owner,selected.it,slot==1?2:0))));
    if (bag.equip==slot || ui.over==a || (ui.dragging && fits)) c.rim(window.inner(3),fits?57:amber,fits?brass:amber);
    if (row.it) {
        itemIcon(row,inside);
        if (row.kind==weapon) {
            auto maxAmmo=game::item_w_max_ammo(row.it);
            if (maxAmmo>0) c.text({inside.x,inside.bottom()-13,inside.w,14},statsPair(row.it->item.charges,maxAmmo)+" +"+num(roundsOf(owner,row.it->item.ammoPid)),cream,2,true);
        }
    }
    c.text({window.x-3,window.y-18,window.w+6,18},upper(slots[slot]),brass,1,true);
    ui.add({window.x,window.y-16,window.w,window.h+16},a,row.it?row.title+tr("   Двойной щелчок: снять    ПКМ: действия","   Double-click to unequip   Right-click for actions"):tr("Перетащите предмет в этот слот","Drag an item to this slot"));
}
void drawRack() {
    auto& c=canvas();
    Obj* p=bag.who();
    if (bag.twoBags) {
        Obj* other=bag.receiver();
        // Names and capacities belong to the column immediately below them.
        // When only two people are present, the central arrows swap packs.
        if(party().size()>2 && !inFight())
            ui.keycap({28,25,248,26},{Verb::Other,1},nameOf(other)+"    v",tr("Выбрать второй рюкзак","Choose the second pack"));
        else ui.header({28,25,248,26},nameOf(other));
        c.metal({26,53,252,169});
        c.glass({25,55,254,373});
        listRowsView({25,55,254,373},1);
        c.text({25,429,254,25},tr("Свободно   ","Free   ")+num(spare(other)),spare(other)<0?red:sand,1,true);
        return;
    }
    selector({28,25,248,26},bag.owner,Verb::Source,nameOf(p));
    int hp=p->critter.health, maxHP=stat(p,7);
    auto body=game::art_id(1,p->artFid&0xfff,0,(p->artFid>>12)&15,0);
    if (p==world::inven_dude) body=world::i_fid;
    c.fit(body,{47,74,89,122},166,bag.rotation);
    c.line(143,80,143,187,88,true);
    c.text({155,79,102,15},tr("ОЗ    ","HP    ")+statsPair(hp,maxHP),green);
    gauge({155,97,96,16},hp,maxHP,hp*3<maxHP?red:green);
    c.text({155,121,102,15},tr("КБ    ","AC    ")+num(stat(p,9)),soft);
    c.text({155,142,102,15},tr("СЛ    ","ST    ")+num(stat(p,0)),soft);
    c.text({155,163,102,15},tr("ОД    ","AP    ")+num(inFight()?p->critter.movePoints:stat(p,8)),soft);
    drawGear(0,{34,235,108,79},p);
    c.emblem(147,237);
    auto* protection=gear(p,0);
    stockName({148,289,125,28},protection?nameOf(protection):tr("Без брони","No armor"),protection?cream:211,true);
    // Match the position of each hand on the dashboard.
    drawGear(2,{34,340,108,78},p);
    drawGear(1,{162,340,108,78},p);
    for(int i=0;i<2;i++) {
        auto* it=gear(p,2-i);
        stockName({29+i*126,420,118,29},it?nameOf(it):tr("Свободно","Free"),it?cream:118,true);
    }
}

void attribute(int dx,int& y,Str name,Str val,int delta=0) {
    auto& c=canvas();
    c.text({dx+792,y,126,16},name,olive);
    c.text({dx+916,y,delta?100:148,16},val,soft,2);
    if (delta) c.text({dx+1018,y,49,16},signedNum(delta),delta>0?green:red,2);
    y+=17;
}
void inspect(const Row& a,Obj* who,int dx=0) {
    auto& c=canvas();
    if (!a.it) {
        c.text({dx+785,150,283,26},tr("Выберите предмет","Select an item"),olive,1);
        return;
    }
    fo::Proto* proto=nullptr;
    if (!util::GetProto(a.pid,&proto)) return;
    auto stats=proto->item;
    const bool selected=bag.selected().it==a.it && !bag.details;
    Str description=protoName(a.pid,1);
    bool more=!description.empty();
    if(selected)bag.detailLimit=0;
    auto notes=[&](Rect rect,Byte tint){
        auto lines=wrap(description,rect.w);
        int step=fontHeight()+2,visible=rect.h/step;
        int last=std::max(0,int(lines.size())-visible);
        more=last>0;
        int start=0;
        if(selected){
            bag.detailLimit=last;
            start=bag.detailOffset=limit(bag.detailOffset,0,last);
        }
        for(int i=0;i<visible && start+i<int(lines.size());++i)
            c.text({rect.x,rect.y+step*i,rect.w,step},lines[start+i],tint);
    };
    int t=a.kind==armor?0:bag.hand;
    Obj* ref=gear(who,t);
    fo::Proto* b=nullptr;
    bool same=(ref && ref!=a.it && game::item_get_type(ref)==a.kind && util::GetProto(ref->protoId,&b));
    {
        Font f(widthOf(a.title)<187?103:101);
        c.text({dx+790,76,277,22},a.title,green,1);
    }
    itemIcon(a,{dx+800,99,259,59},135);
    c.line(dx+793,159,dx+1066,159,88,true);
    int y=161;
    if (a.kind==weapon || a.kind==armor) {
        Str vs;
        if(same)vs=tr("Сравнение: ","Compare with ")+nameOf(ref);
        else if(ref==a.it || (bag.equip>=0 && who==a.bag && gear(who,bag.equip)==a.it))
            vs=tr("Экипировано   ","Equipped   ")+Str(slots[ref==a.it?t:bag.equip]);
        else vs=tr("Слот: ","Slot ")+Str(slots[t]);
        c.text({dx+792,y,275,16},vs,sand);
        y+=17;
    }
    if(a.kind==weapon) {
        auto gun=stats.weapon;
        attribute(dx,y,tr("Урон","Damage"),num(gun.minDamage)+"-"+num(gun.maxDamage),same?gun.maxDamage-b->item.weapon.maxDamage:0);
        attribute(dx,y,tr("Дальность","Range"),num(gun.maxRange[0]),same?gun.maxRange[0]-b->item.weapon.maxRange[0]:0);
        Str mode=attacks(stats);
        bool legal=who==player() || game::ai_can_use_weapon(who,a.it,bag.hand==1?2:0);
        Str verdict=legal?(stat(who,0)<gun.minStrength?tr("Не хватает силы","Not enough Strength"):nameOf(who)):tr("Не может использовать","Cannot use");
        c.text({dx+792,y,275,16},mode,soft);y+=17;
        c.text({dx+792,y,275,16},tr("Сила ","Strength ")+num(gun.minStrength)+"    "+verdict,
               legal && stat(who,0)>=gun.minStrength?olive:amber);y+=17;
        if (gun.maxAmmo>0) {
            int pid=a.it->item.ammoPid>0?a.it->item.ammoPid:gun.ammoPid;
            int extra=roundsOf(who,pid);
            attribute(dx,y,tr("Магазин","Capacity"),statsPair(a.it->item.charges,gun.maxAmmo)+(extra?"   +"+num(extra):""));
            c.text({dx+792,y,275,16},protoName(pid),soft);
            y+=17;
        }
    } else if(a.kind==armor) {
        attribute(dx,y,tr("Класс брони","Armor Class"),num(stats.armor.armorClass),same?stats.armor.armorClass-b->item.armor.armorClass:0);
        const char* types[]={tr("Обычный","Normal"),tr("Лазер","Laser"),tr("Огонь","Fire"),tr("Плазма","Plasma"),tr("Электричество","Electric"),tr("ЭМИ","EMP"),tr("Взрыв","Explosive")};
        for (int n:{0,1,2,3,6}) {
            int i=n;
            attribute(dx,y,types[i],statsPair(stats.armor.damageThreshold[n],stats.armor.damageResistance[n])+"%",same?stats.armor.damageResistance[n]-b->item.armor.damageResistance[n]:0);
        }
    } else if(a.kind==ammo) {
        attribute(dx,y,tr("Кол-во патронов","Rounds"),num(a.rounds()));
        attribute(dx,y,tr("Множитель","Multiplier"),statsPair(stats.ammo.damageMult,stats.ammo.damageDiv));
        attribute(dx,y,tr("КБ цели","Target AC"),signedNum(stats.ammo.acAdjust));
        attribute(dx,y,tr("Сопротивление","Resistance"),signedNum(stats.ammo.drAdjust)+"%");
    } else {
        notes({dx+793,166,271,118},soft);
        y=285;
    }
    if (y<=270 && (a.kind==weapon || a.kind==ammo)) {
        notes({dx+793,y+3,272,282-y},olive);
    }
    c.line(dx+793,285,dx+1066,285,88,true);
    if(a.pid==moneyPid && a.bag){
        c.text({dx+792,287,275,17},nameOf(a.bag),soft);
        c.text({dx+792,304,275,17},tr("Сумма   $","Amount   $")+num(a.qty),green);
    }else{
        Str weight=a.weight?tr("Вес ","Weight ")+num(a.weight):Str(tr("Без веса","Weightless"));
        if(a.qty>1)weight+=a.weight?" x "+num(a.qty)+tr("   Всего ","   Total ")+num(a.weight*a.qty):tr("    В стопке ","    In stack ")+num(a.qty);
        c.text({dx+792,287,275,17},weight,soft);
        Str price=trading()?tr("Цена $","Price $"):tr("Цена $","Value $");
        c.text({dx+792,304,275,17},price+num(a.unitPrice())+(a.qty>1?tr("   Стопка $","   Stack $")+num(a.totalPrice()):""),green);
    }
    Str tip;
    if(more)tip=bag.detailLimit>0 && selected?
        tr("Колесо прокручивает текст, щелчок открывает описание","Scroll to read or click for the full description"):
        tr("Открыть полное описание","Read the full description");
    ui.add({dx+778,70,303,263},{Verb::Inspect},tip);
}
Str defaultVerb(const Row& a) {
    if (bag.equip>=0) return tr("Снять","Unequip");
    if(a.kind==container) return tr("Открыть","Open");
    if(a.kind==drug) return tr("Применить","Use");
    if(a.kind==weapon) return tr("Взять в руку","Equip");
    if(a.kind==armor) return tr("Надеть","Wear");
    if(a.kind==ammo) return tr("Зарядить","Reload");
    return tr("Применить","Use");
}
Str giveLabel(){
    if(!bag.twoBags)return tr("Передать","Give");
    return bag.focus?tr("Передать  >","Give  >"):tr("<  Передать","<  Give");
}
void inventoryHeading(Rect r){
    if(!bag.list[0].path.empty()){
        ui.keycap(r,{Verb::Back},tr("<  Назад","<  Back"),nameOf(bag.list[0].resolve(bag.who())));return;
    }
    if(bag.twoBags)selector(r,bag.owner,Verb::Source,nameOf(bag.who()));
    else ui.header(r,tr("Инвентарь","Inventory"));
}
Str switchPackHint(){
    return bag.twoBags?tr("Вернуться к экипировке","Return to equipment"):tr("Показать рюкзак получателя","Show the recipient's pack");
}
void drawInspector() {
    auto a=bag.selected();
    auto& c=canvas();
    bool hand=a.it && (a.kind==weapon || a.kind==ammo);
    ui.header({772,25,hand?167:315,26},tr("Осмотр","Inspect"));
    if(hand)ui.keycap({943,25,144,26},{Verb::Hand},bag.hand==1?tr("Правая рука","Right hand"):tr("Левая рука","Left hand"),tr("Выбрать руку для сравнения и экипировки","Choose a hand to compare or equip"));
    inspect(a,bag.comparison());
    if(!a.it) return;
    bool own=bag.equip<0 && isMember(a.bag);
    bool canUse=(!inFight() || a.bag==player()) && (own || bag.equip>=0 || a.kind==container);
    bool give=!inFight() && bag.equip<0 && (bag.outgoing()!=a.bag);
    Str giveHint=give?tr("Передать получателю. Ctrl: часть, Shift: всё","Give to the recipient. Ctrl for quantity, Shift for all"):
        inFight()?tr("В бою обмен недоступен","Cannot transfer items in combat"):tr("Нет второго получателя","No other recipient");
    bool cash=a.pid==moneyPid && bag.equip<0;
    if(cash){
        c.slit({771,352,317,29});
        if(give){
            Obj* to=bag.outgoing();
            c.text({778,353,205,26},tr("Кому   ","To   ")+nameOf(to),soft);
            c.text({983,353,97,26},"$"+num(game::item_caps_total(to)),green,2);
            ui.add({771,352,317,29},{},tr("У получателя до передачи","Recipient's balance before transfer"));
        }else c.text({779,353,301,26},giveHint,olive,1);
        ui.keycap({771,385,153,29},{Verb::Transfer},giveLabel(),giveHint,false,give);
        ui.keycap({929,385,159,29},{Verb::Pin},a.fav?tr("В избранном","Favorite"):tr("Избранное","Favorites"),tr("Запомнить тип предмета","Keep this item type in favorites"),a.fav);
        ui.keycap({771,418,317,29},{Verb::More},tr("Действия","Actions"),tr("Меню предмета","Item menu"));
        return;
    }
    ui.keycap({771,352,153,29},{Verb::ItemUse},defaultVerb(a),canUse?tr("Действие с предметом","Use the selected item"):tr("В бою доступен только активный персонаж","Only the active character can act in combat"),false,canUse);
    ui.keycap({929,352,159,29},{Verb::Transfer},giveLabel(),giveHint,false,give);
    ui.keycap({771,385,153,29},{Verb::Pin},a.fav?tr("В избранном","Favorite"):tr("Избранное","Favorites"),tr("Запомнить тип предмета","Keep this item type in favorites"),a.fav);
    ui.keycap({929,385,159,29},{Verb::Mark},tr("На продажу","For sale"),a.protectedItem?tr("Защищён от массовой продажи","Excluded from Sell Junk"):tr("Пометить одну стопку","Mark one stack for sale"),a.junk,!a.protectedItem && bag.equip<0);
    if(canBindItem(a))ui.keycap({771,418,153,29},{Verb::Shortcut},tr("Быстрый слот","Quick slot"),tr("Выберите слот или перетащите предмет на панель","Pick a slot or drag the item to the panel"));
    else ui.keycap({771,418,153,29},{Verb::Inspect},tr("Описание","Description"),tr("Открыть полное описание предмета","Read the full item description"));
    ui.keycap({929,418,159,29},{Verb::More},tr("Действия","Actions"),tr("Меню предмета","Item menu"));
}
void drawInventory() {
    auto& c=canvas();
    drawRack();
    auto& list=bag.list[0];
    if(party().size()<2 && !bag.twoBags && !bag.group) {
        if(list.path.empty())ui.header({304,25,440,26},tr("Инвентарь","Inventory"));
        else ui.keycap({304,25,440,26},{Verb::Back},tr("<  Назад","<  Back"));
    } else {
        inventoryHeading({304,25,201,26});
        ui.keycap({509,25,104,26},{Verb::Group},bag.group?tr("Весь отряд","Entire party"):tr("Отряд","Party"),tr("Общий список с указанием владельцев","List everyone's items by owner"),bag.group);
        ui.keycap({617,25,127,26},{Verb::Display},bag.twoBags?tr("Экипировка","Equipment"):tr("Два рюкзака","Two packs"),switchPackHint(),bag.twoBags);
    }
    listControls({304,56,440,80},0);
    listRowsView({302,139,444,317},0,listRows,bag.group);
    drawInspector();
    Obj* who=bag.who();
    auto loadGauge=[&](int x,int width,Obj* person){
        int amount=burden(person),capacity=stat(person,12);
        c.text({x,474,60,19},tr("ВЕС","WT"),brass,0,true);
        c.text({x+61,474,width-62,19},statsPair(amount,capacity),amount>capacity?red:cream,2,true);
        gauge({x,494,width,15},amount,capacity,amount>capacity?red:green);
    };
    loadGauge(33,238,bag.twoBags?bag.receiver():who);
    if(bag.twoBags)loadGauge(303,202,who);
    else if(!inFight() && party().size()>1)
        ui.keycap({300,478,210,29},{Verb::Other,1},tr("Кому: ","To ")+nameOf(bag.outgoing()),
            tr("ЛКМ открывает список получателей, ПКМ переключает по кругу","Click to choose a recipient. Right-click to cycle"));
    else {
        c.slit({300,478,210,29});
        c.text({310,478,190,29},inFight()?tr("Ход   ","Turn   ")+nameOf(player()):
            tr("Свободно   ","Free   ")+num(spare(who)),soft,1,true);
    }
    c.slit({519,478,414,29});
    Str msg=ui.status;
    if(msg.empty())msg=party().size()>1?tr("Деньги отряда  $","Party cash  $")+num(partyMoney())+tr("    Свободно: ","    Free ")+num(spare(who)):
        tr("Деньги  $","Cash  $")+num(partyMoney());
    if(inFight() && ui.status.empty())msg=tr("Рюкзак открыт    /    Действия внутри   0 ОД","Pack open    /    Actions inside   0 AP");
    c.text({529,478,395,29},msg,ui.status.empty()?soft:sand);
    ui.push({943,478,139,29},{Verb::Close},tr("ГОТОВО","DONE"),tr("Закрыть инвентарь","Close inventory")+keys.closeHint(Bag));
}
} // namespace refit
