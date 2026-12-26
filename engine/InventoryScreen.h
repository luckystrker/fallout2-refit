// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

namespace refit {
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
    ui.keycap({rect.x,rect.y,30,rect.h},{action,-1},"<","Предыдущий персонаж");
    ui.header({rect.x+32,rect.y,rect.w-64,rect.h},title);
    ui.keycap({rect.right()-30,rect.y,30,rect.h},{action,1},">","Следующий персонаж");
    ui.add({rect.x+32,rect.y,rect.w-64,rect.h},{action,1},"Переключить персонажа");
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
        if(narrow && i) {const char* shortNames[]={"Все","Оруж.","Броня","Боепр.","Леч.","Квест","Разн."};t=shortNames[i];}
        ui.keycap({x,r.y+28,bw-1,24},{Verb::Filter,i,pane},t,num(i+1)+"  "+categories[i],i==list.cat);
        x+=bw;
    }
    int half=(r.w-36)/2;
    ui.keycap({r.x,r.y+55,half,24},{Verb::Sort,0,pane},sortNames[list.order],"Сортировка. ПКМ в обратном порядке");
    ui.keycap({r.x+half+2,r.y+55,32,24},{Verb::Direction,0,pane},list.reverse?"-":"+","Обратить порядок строк");
    ui.keycap({r.x+half+36,r.y+55,r.w-half-36,24},{Verb::Show,0,pane},extraNames[list.show],"Все, избранное или на продажу",list.show!=0);
}

void listRowsView(Rect r,int pane,int rows=listRows,bool showOwner=false) {
    auto& c=canvas();
    auto& list=bag.list[pane];
    bool slim=r.w<300;
    int x=r.x+16,w=r.w-32;
    int iconWidth=slim?34:52;
    int y=r.y+15;
    int margin=slim?68:89;
    int each=(r.h-47)/rows;
    int left=x+iconWidth;
    int right=x+w;
    ui.add(r,{Verb::Scroll,0,pane},"Колесо прокручивает список");
    Str count=num(int(list.rows.size()));
    c.text({x+4,y,w-margin-8,15},"ПРЕДМЕТЫ  "+count,sand);
    c.text({right-margin-1,y,margin/2,15},"ШТ.",sand,2);
    c.text({right-margin/2,y,margin/2-3,15},"ВЕС",sand,2);
    y+=17;
    c.fill({x,y,w,1},87);
    if (list.rows.empty()) {
        c.text({x+3,y+31,w-6,22},list.query.empty()?"Здесь пусто":"Нет совпадений",olive,1);
        if (!list.query.empty() || list.cat || list.show)
            ui.keycap({x+8,y+64,w-16,24},{Verb::Clear,1,pane},"Сбросить фильтры");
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
        int freeWidth=right-margin-left-extra-3;
        int tw=widthOf(name);
        if (!slim && tw>freeWidth && rr.h>=28) {
            auto words=wrap(name,freeWidth);
            if (words.size()>=2) {
                c.text({left+extra,rr.y+1,freeWidth,13},words[0],active?green:soft);
                c.text({left+extra,rr.y+14,freeWidth,13},name.substr(words[0].size()+1),active?green:soft);
            } else c.text({left+extra,rr.y,freeWidth,rr.h},name,soft);
        } else c.text({left+extra,rr.y,freeWidth,rr.h},name,active?green:soft);
        c.text({right-margin,rr.y,margin/2-1,rr.h},num(a.qty),active?green:cream,2);
        c.text({right-margin/2,rr.y,margin/2-3,rr.h},num(a.weight*a.qty),active?green:olive,2);
        ui.add(rr,act,name+"   "+num(a.weight)+" за шт.   $"+num(a.price));
    }
    int total=int(list.rows.size());
    if(total>rows) {
        int ht=rows*each;
        int pos=ht*list.start/total;
        c.fill({right+3,y+1,3,ht},ink);
        c.fill({right+3,y+1+pos,3,ht*rows/total},olive);
    }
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
        (slot==0?selected.kind==armor:(selected.kind==ammo?row.kind==weapon && game::item_w_can_reload(row.it,selected.it):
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
    ui.add({window.x,window.y-16,window.w,window.h+16},a,row.it?row.title+"   ПКМ: снять":"Перетащите предмет в этот слот");
}
void drawRack() {
    auto& c=canvas();
    Obj* p=bag.who();
    selector({28,25,248,26},bag.owner,Verb::Source,nameOf(p));
    if (bag.twoBags) {
        c.metal({26,53,252,169});
        c.glass({25,87,254,341});
        ui.keycap({27,57,250,26},{Verb::Other,1},"Кому: "+nameOf(bag.receiver()),"Выберите получателя");
        listRowsView({25,87,254,341},1);
        c.text({25,429,258,25},"Свободно   "+num(spare(bag.receiver())),sand,1,true);
        return;
    }
    int hp=p->critter.health, maxHP=stat(p,7);
    auto body=game::art_id(1,p->artFid&0xfff,0,(p->artFid>>12)&15,0);
    if (p==world::inven_dude) body=world::i_fid;
    c.fit(body,{47,74,89,122},166,bag.rotation);
    c.line(143,80,143,187,88,true);
    c.text({155,79,102,15},"ОЗ    "+statsPair(hp,maxHP),green);
    gauge({155,97,96,16},hp,maxHP,hp*3<maxHP?red:green);
    c.text({155,121,102,15},"КБ    "+num(stat(p,9)),soft);
    c.text({155,142,102,15},"СЛ    "+num(stat(p,0)),soft);
    c.text({155,163,102,15},"ОД    "+num(inFight()?p->critter.movePoints:stat(p,8)),soft);
    drawGear(0,{34,235,108,79},p);
    c.emblem(147,237);
    auto* protection=gear(p,0);
    c.text({148,290,125,25},protection?nameOf(protection):"Без брони",protection?cream:211,1,true);
    drawGear(1,{34,340,108,78},p);
    drawGear(2,{162,340,108,78},p);
    for(int i=0;i<2;i++) {
        auto* it=gear(p,1+i);
        c.text({29+i*126,420,118,29},it?nameOf(it):"Свободно",it?cream:118,1,true);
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
        c.text({dx+785,150,283,26},"Выберите предмет",olive,1);
        return;
    }
    fo::Proto* proto=nullptr;
    if (!util::GetProto(a.pid,&proto)) return;
    auto stats=proto->item;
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
        Str vs=same?"Сравнение: "+nameOf(ref):(ref==a.it?"Экипировано":"Слот: "+Str(slots[t]));
        c.text({dx+792,y,275,16},vs,sand);
        y+=17;
    }
    if(a.kind==weapon) {
        auto gun=stats.weapon;
        attribute(dx,y,"Урон",num(gun.minDamage)+"-"+num(gun.maxDamage),same?gun.maxDamage-b->item.weapon.maxDamage:0);
        attribute(dx,y,"Дальность",num(gun.maxRange[0]),same?gun.maxRange[0]-b->item.weapon.maxRange[0]:0);
        Str mode=attacks(stats);
        bool legal=who==player() || game::ai_can_use_weapon(who,a.it,bag.hand==1?2:0);
        Str verdict=legal?(stat(who,0)<gun.minStrength?"Не хватает силы":nameOf(who)):"Не может использовать";
        c.text({dx+792,y,275,16},mode,soft);y+=17;
        c.text({dx+792,y,275,16},"Сила "+num(gun.minStrength)+"    "+verdict,
               legal && stat(who,0)>=gun.minStrength?olive:amber);y+=17;
        if (gun.maxAmmo>0) {
            int pid=a.it->item.ammoPid>0?a.it->item.ammoPid:gun.ammoPid;
            attribute(dx,y,"Магазин",statsPair(a.it->item.charges,gun.maxAmmo)+"   +"+num(roundsOf(who,pid)));
            c.text({dx+792,y,275,16},protoName(pid),soft);
            y+=17;
        }
    } else if(a.kind==armor) {
        attribute(dx,y,"Класс брони",num(stats.armor.armorClass),same?stats.armor.armorClass-b->item.armor.armorClass:0);
        const char* types[]={"Обычный","Лазер","Огонь","Плазма","Электричество","ЭМИ","Взрыв"};
        for (int n:{0,1,2,3,6}) {
            int i=n;
            attribute(dx,y,types[i],statsPair(stats.armor.damageThreshold[n],stats.armor.damageResistance[n])+"%",same?stats.armor.damageResistance[n]-b->item.armor.damageResistance[n]:0);
        }
    } else if(a.kind==ammo) {
        attribute(dx,y,"Кол-во патронов",num((a.qty-1)*stats.ammo.packSize+a.it->item.charges));
        attribute(dx,y,"Множитель",statsPair(stats.ammo.damageMult,stats.ammo.damageDiv));
        attribute(dx,y,"КБ цели",signedNum(stats.ammo.acAdjust));
        attribute(dx,y,"Сопротивление",signedNum(stats.ammo.drAdjust)+"%");
    } else {
        c.paragraph({dx+793,166,271,118},protoName(a.pid,1),soft,bag.detailOffset);
        y=285;
    }
    if (y<=270 && (a.kind==weapon || a.kind==ammo)) {
        c.paragraph({dx+793,y+3,272,284-y},protoName(a.pid,1),olive,bag.detailOffset);
    }
    c.line(dx+793,285,dx+1066,285,88,true);
    c.text({dx+792,287,275,17},"Вес "+num(a.weight)+" x "+num(a.qty)+"   Всего "+num(a.weight*a.qty),soft);
    c.text({dx+792,304,275,17},"Цена $"+num(a.price)+(a.qty>1?"   Стопка $"+num(a.price*a.qty):""),green);
    ui.add({dx+778,70,303,263},{Verb::Inspect},protoName(a.pid,1));
}
Str defaultVerb(const Row& a) {
    if (bag.equip>=0) return "Снять";
    if(a.kind==container) return "Открыть";
    if(a.kind==drug) return "Принять";
    if(a.kind==weapon) return "Взять в руку";
    if(a.kind==armor) return "Надеть";
    if(a.kind==ammo) return "Зарядить";
    return "Применить";
}
void drawInspector() {
    auto a=bag.selected();
    auto& c=canvas();
    ui.header({772,25,167,26},"Осмотр");
    ui.keycap({943,25,144,26},{Verb::Hand},bag.hand==1?"Правая рука":"Левая рука","Выбрать руку для сравнения и экипировки");
    inspect(a,bag.comparison());
    if(!a.it) return;
    bool own=bag.equip<0 && isMember(a.bag);
    bool canUse=(!inFight() || a.bag==player()) && (own || bag.equip>=0 || a.kind==container);
    bool give=!inFight() && bag.equip<0 && (a.bag!=bag.receiver() || bag.focus==1 || party().size()>1);
    ui.keycap({771,352,153,29},{Verb::ItemUse},defaultVerb(a),canUse?"Действие с предметом":"В бою доступен только активный персонаж",false,canUse);
    ui.keycap({929,352,159,29},{Verb::Transfer},"Передать",give?"Передать получателю. Ctrl: часть, Shift: всё":inFight()?"В бою обмен недоступен":"Нет второго получателя",false,give);
    ui.keycap({771,385,153,29},{Verb::Pin},a.fav?"В избранном":"Избранное","Запомнить тип предмета",a.fav);
    ui.keycap({929,385,159,29},{Verb::Mark},"На продажу",a.protectedItem?"Защищён от массовой продажи":"Пометить одну стопку",a.junk,!a.protectedItem && bag.equip<0);
    ui.keycap({771,418,153,29},{Verb::Shortcut},"Быстрый слот","Назначить на клавишу 1-0",false,own || bag.equip>=0);
    ui.keycap({929,418,159,29},{Verb::More},"Действия","Меню предмета");
}
void drawInventory() {
    auto& c=canvas();
    drawRack();
    auto& list=bag.list[0];
    ui.header({304,25,201,26},"Инвентарь");
    ui.keycap({509,25,104,26},{Verb::Group},bag.group?"Весь отряд":"Отряд","Общий список с указанием владельцев",bag.group);
    ui.keycap({617,25,127,26},{Verb::Display},bag.twoBags?"Экипировка":"Два рюкзака","Показать рюкзак получателя",bag.twoBags);
    if (!list.path.empty()) ui.keycap({304,25,201,26},{Verb::Back},"<  Назад");
    listControls({304,56,440,80},0);
    listRowsView({302,139,444,317},0,listRows,bag.group);
    drawInspector();
    Obj* who=bag.who();
    int kg=burden(who), limitKg=stat(who,12);
    c.text({34,474,96,19},"ВЕС",brass,0,true);
    c.text({100,474,169,19},statsPair(kg,limitKg),kg>limitKg?red:cream,2,true);
    gauge({33,494,238,15},kg,limitKg,kg>limitKg?red:green);
    ui.keycap({300,478,210,29},{Verb::Other,1},party().size()>1?"Кому: "+nameOf(bag.receiver()):"Без спутников",
        "ЛКМ открывает список получателей, ПКМ переключает по кругу",false,party().size()>1);
    c.slit({519,478,414,29});
    Str msg=ui.status.empty()?"Деньги отряда  $"+num(partyMoney())+"    Свободно: "+num(spare(who)):ui.status;
    c.text({529,478,395,29},msg,ui.status.empty()?soft:sand);
    ui.push({943,478,139,29},{Verb::Close},"ГОТОВО","Закрыть инвентарь   [I / Esc]");
}
} // namespace refit
