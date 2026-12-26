// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace refit {
Str keyHint(int id){
    if(id<=0 || id>=CommandCount)return {};
    auto key=keys.get(id);
    return Str(commands[id].label)+(key?"   ["+keys.name(id)+"]":"");
}
Str priceHint(Str label,int cost){
    return label+(inFight() && cost>0?"   /   "+num(cost)+" ОД":"")+
        (!affordable(cost)?"   Не хватает ОД":"");
}
int interfaceZoom(){
    return uiScale?uiScale:(screenW()>=2240 && screenH()>=1200?2000:
        screenW()>=1680 && screenH()>=960?1500:1000);
}
int fieldZoom(){
    return std::max(500,std::min({interfaceZoom(),screenW()*1000/800,screenH()*1000/480}));
}
Str handHint(const Arm& arm){
    Str result=arm.name;
    if(arm.it && arm.isWeapon){
        fo::Proto* def=nullptr;
        if(util::GetProto(arm.it->protoId,&def) && def){
            auto& w=def->item.weapon;
            result+="    Урон "+num(w.minDamage)+"-"+num(w.maxDamage)+"    Дальность "+num(w.maxRange[0]);
            if(arm.cap)result+="    "+arm.round+"    "+statsPair(arm.loaded,arm.cap)+"    В запасе "+num(arm.reserve);
        }
    }
    if(arm.blocked)return result+"    Рука недоступна";
    if(!arm.active)return result+"    Выбрать руку";
    auto mode=arm.current();
    return priceHint(result+"    "+mode.name,mode.cost)+"    ПКМ    Сменить режим";
}
void paintArm(Panel& p,Rect r,const Arm& arm){
    auto& c=p.surface.raster;
    auto a=Act{Verb::Hand,arm.side};
    auto info=arm.current();
    bool ok=!arm.blocked && (!arm.active || affordable(info.cost));
    p.add(r,a,handHint(arm),!arm.blocked);
    Rect grip{r.x,r.y,r.w,r.h-21};
    c.socket(grip);
    if(arm.active){
        c.rim(grip.inner(4),amber,brass);
        c.decal(83,r.x+10,r.y+11);
    }
    if(p.over==a || p.pressed==a)c.rim(grip.inner(5),p.pressed==a?amber:cream,brass);
    int pad=r.w>120?12:7;
    Rect picture{grip.x+pad,grip.y+20,grip.w-pad*2,grip.h-26};
    if(arm.fid>0)c.fit(arm.fid,picture,130);
    else c.fit(artBase+39,picture);
    c.text({r.x+17,r.y+6,r.w-27,15},arm.name,arm.active?cream:sand,1,true);
    if(!ok)c.dim(picture);
    if(arm.cap){
        Act ammoId{Verb::Magazine,arm.side};
        Rect tray{r.x,r.bottom()-22,r.w,22};
        c.slit(tray);
        Str n=statsPair(arm.loaded,arm.reserve);
        int size=std::min(tray.w-14,widthOf(n)+4);
        auto tone=p.over==ammoId?cream:arm.loaded?green:amber;
        c.text({tray.x+6,tray.y+1,tray.w-size-11,20},arm.round,tone);
        c.text({tray.right()-size-6,tray.y+1,size,20},n,tone,2);
        p.add(tray,ammoId,arm.round+"    В магазине "+statsPair(arm.loaded,arm.cap)+"    В запасе "+num(arm.reserve)+"    Выбор патронов");
    }else{
        Str label=arm.side?"ПРАВАЯ":"ЛЕВАЯ";
        if(arm.active && !arm.blocked && !info.name.empty())label=info.name+"  "+num(info.cost);
        c.text({r.x+3,r.bottom()-22,r.w-6,21},arm.blocked?"НЕДОСТУПНО":label,ok?brass:red,1,true);
    }
}
struct Dashboard {
    DisplayLog monitor;
    Arm hands[2];
    int offset=0,moveCost=0,moveExtra=0;
    int reviewCost(Act a){
        if(a.v==Verb::Trigger && a.n==Bag)return inventoryCost();
        if(a.v==Verb::Hand && a.n==activeHand())return hands[a.n].current().cost;
        if(a.v==Verb::Attack)for(auto& attack:hands[activeHand()].modes)if(attack.mode==a.n)return attack.cost;
        if(a.v==Verb::Magazine || a.v==Verb::Rounds)return game::item_mp_cost(player(),6+(a.v==Verb::Magazine?a.n:a.pane),0);
        if(a.v==Verb::HotSlot)return quickCost(shortcut(player(),a.n));
        return a.v==Verb::None?moveCost:0;
    }
    void navigation(Panel& p,Rect r){
        int ids[]={Bag,Character,Skills,AreaMap,Pip,Orders};
        const char* titles[]={"Снар.","Герой","Навыки","Карта","Пип-Бой","Отряд"};
        for(int n=0;n<6;++n){
            int id=ids[n];
            int cost=id==Bag?inventoryCost():0;
            auto caption=cost?Str(titles[n])+" "+num(cost):titles[n];
            Rect key{r.x,r.y+n*r.h/6,r.w,(n+1)*r.h/6-n*r.h/6};
            p.keycap(key,{Verb::Trigger,id},caption,priceHint(keyHint(id),cost),
                id==Pip && quests.unread>0,affordable(cost) && (!inFight() || (id!=Pip && id!=AreaMap)));
        }
    }
    void modes(Panel& p,Rect r){
        auto& hand=hands[activeHand()];
        if(hand.blocked || hand.modes.empty()){
            p.surface.raster.text(r,"НЕТ АТАК",brass,1,true);
            return;
        }
        int size=int(hand.modes.size()),step=std::min(29,r.h/size);
        int y=r.y+(r.h-step*size)/2;
        for(auto& attack:hand.modes){
            bool current=attack.mode==hand.mode;
            bool reload=attack.mode==5,aim=attack.mode==2 || attack.mode==4;
            Str caption=reload?"Зарядить":attack.name;
            if(aim)caption="Прицел "+num(attack.mode/2);
            if(r.w<100 && reload)caption="Заряд";
            if(r.w<100 && attack.name=="Одиночный")caption="Один.";
            if(r.w<100 && aim)caption="Цель "+num(attack.mode/2);
            if(r.w<100 && attack.name=="Применить")caption="Исп.";
            caption+="  "+num(attack.cost);
            p.keycap({r.x,y,r.w,step},{Verb::Attack,attack.mode,hand.side},caption,
                priceHint(attack.name+"   /   "+hand.name,attack.cost),current,affordable(attack.cost));
            y+=step;
        }
    }
    void combat(Panel& p,Rect r){
        auto& c=p.surface.raster;
        if(r.w>=80)c.metal(r);
        if(inFight()){
            bool yours=worldInputAllowed();
            c.slit({r.x+3,r.y+2,r.w-6,22});
            c.text({r.x+6,r.y+3,r.w-12,19},yours?"ВАШ ХОД":"ОЖИДАНИЕ",yours?green:amber,1);
            p.push({r.x+2,r.y+28,r.w-4,32},{Verb::Trigger,EndTurn},"ХОД",keyHint(EndTurn),yours);
            p.keycap({r.x+2,r.bottom()-30,r.w-4,27},{Verb::Trigger,EndFight},"Конец",keyHint(EndFight),false,yours);
        }else{
            p.push({r.x+1,r.y+3,r.w-2,31},{Verb::Trigger,Fight},"БОЙ",keyHint(Fight));
            p.keycap({r.x+1,r.y+36,r.w-2,26},{Verb::Trigger,Wait},"Отдых",keyHint(Wait));
            p.keycap({r.x+1,r.y+64,r.w-2,r.h-66},{Verb::Trigger,0},"Меню","Меню игры    [Esc]");
        }
    }
    void belt(Panel& p,Rect r){
        for(int i=0;i<10;++i){
            Rect slot{r.x+r.w*i/10,r.y,r.w*(i+1)/10-r.w*i/10,r.h};
            auto h=shortcut(player(),i);
            auto cmd=Act{Verb::HotSlot,i};
            bool active=field.targetSlot==i;
            drawSlot(p.surface.raster,slot,h,i,p.over==cmd,p.pressed==cmd || active);
            Str hint=h.title.empty()?"Назначьте предмет в инвентаре или навык в списке":h.title;
            if(h.pid)hint+=h.count?"   x"+num(h.count):"   Нет в запасе";
            if(h.kind==weapon)hint+="    ПКМ   Во вторую руку";
            if(h.kind==drug)hint+="    ПКМ   Выбрать цель";
            hint+=keys.hint(Slot1+i);
            if(h.pid || h.skill>=0)hint+="    Ctrl + ПКМ    Убрать";
            int cost=quickCost(h);
            if(!affordable(cost))p.surface.raster.dim(slot.inner(4));
            p.add(slot,cmd,priceHint(hint,cost));
        }
    }
    void draw(Panel& p){
        auto& c=p.surface.raster;
        int w=c.w;
        p.areas.clear();
        hands[0].read(0);hands[1].read(1);
        int nav=limit(w/12,72,97);
        int health=limit(w/7,128,158);
        int area=limit((w-400)*39/100,170,372);
        int modesW=limit(w/9,81,126);
        int combatW=limit(w/11,73,106);
        int dock=area+nav+health+8;
        int armW=(w-dock-modesW-combatW-10)/2;
        c.metal({0,0,w,c.h});
        c.part(16,{246,0,195,9},{4,0,w-8,8},false,true);
        c.part(16,{263,94,177,5},{0,c.h-5,w,5},false,true);
        {TextSize logSize(std::min(textPercent,125));monitor.draw(p,{2,4,area,148});}
        TextSize narrowText(w<1000?100:std::min(110,textPercent));
        navigation(p,{area+3,7,nav,144});
        vitals(p,{area+nav+5,6,health,145},reviewCost(p.over),moveExtra);
        for(int n=0;n<2;++n)paintArm(p,{dock+armW*n,6,armW-1,96},hands[n]);
        modes(p,{dock+armW*2+2,7,modesW,93});
        combat(p,{w-combatW-6,6,combatW,96});
        belt(p,{dock,103,w-dock-7,48});
    }
    void ammunition(Panel& p,int side){
        auto& c=p.surface.raster;
        p.areas.clear();Rect outer{0,0,c.w,c.h};c.body(outer);
        auto* gun=handItem(player(),side);
        auto ammoRows=cartridges(player(),gun);
        auto& arm=hands[side];
        int per=std::max(1,(c.h-86)/49),n=int(ammoRows.size());
        int cost=inFight()?int(game::item_mp_cost(player(),6+side,0)):0;
        offset=limit(offset,0,std::max(0,n-per));
        p.header({15,13,c.w-62,30},arm.name+"    /    "+statsPair(arm.loaded,arm.cap));
        p.keycap({c.w-45,13,30,30},{Verb::Cancel},"X","Закрыть");
        c.glass({15,45,c.w-30,c.h-62});
        if(!n)c.text({28,56,c.w-56,c.h-90},"Нет подходящих патронов",amber,1);
        for(int i=offset;i<std::min(n,offset+per);++i){
            auto& row=ammoRows[i];
            Rect line{30,57+(i-offset)*49,c.w-60,47};
            Act cmd{Verb::Rounds,row.id,side};
            if(p.over==cmd)c.rim(line,olive,soft);
            c.fit(row.fid,{33,line.y+4,54,37},115);
            bool swap=gun && !row.matches && gun->item.ammoPid!=row.id && game::item_w_can_unload(gun);
            bool ok=affordable(cost) && (swap || (row.matches && arm.loaded<arm.cap));
            auto name=row.name+"   x"+num(row.amount)+(swap?"    /    Заменить":"");
            c.text({91,line.y+2,line.w-66,19},name,ok?green:sand);
            Str help=ok?row.details+((cost>0)?"    "+num(cost)+" ОД":Str{}):
                !affordable(cost)?"Не хватает ОД":arm.loaded==arm.cap?"Магазин полон":(!row.matches?"Сначала разрядите оружие":"Не хватает ОД");
            c.text({91,line.y+22,line.w-66,21},help,ok?soft:amber);
            if(arm.pid==row.id)c.decal(83,line.right()-9,line.cy()-2);
            p.add(line,cmd,priceHint(row.name+"    "+row.details,cost),ok);
        }
        if(n>per)c.text({34,c.h-35,c.w-68,17},statsPair(offset+per,n),brass,2);
    }
};
} // namespace refit
