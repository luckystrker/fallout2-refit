// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace refit {
Str keyHint(int id){
    if(id<=0 || id>=CommandCount)return {};
    auto key=keys.get(id);
    return Str(commands[id].label())+(key?"   ["+keys.name(id)+"]":"");
}
Str priceHint(Str label,int cost){
    return label+(inFight() && cost>0?"   /   "+num(cost)+tr(" ОД"," AP"):"")+
        (!affordable(cost)?tr("   Не хватает ОД","   Not enough AP"):"");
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
            result+=tr("\nУрон ","\nDamage ")+num(w.minDamage)+"-"+num(w.maxDamage)+tr("   /   Дальность ","   /   Range ")+num(w.maxRange[0]);
            if(arm.cap)result+="\n"+arm.round+"    "+statsPair(arm.loaded,arm.cap)+tr("   /   В запасе ","   /   In reserve ")+num(arm.reserve);
        }
    }
    if(arm.blocked)return result+tr("\nРука недоступна","\nHand disabled");
    if(!arm.active)return result+tr("\nЛКМ  /  Выбрать руку","\nClick  /  Select hand");
    auto mode=arm.current();
    return priceHint(result+"\n"+mode.name,mode.cost)+tr("\nПКМ  /  Сменить режим","\nRight-click  /  Change mode");
}
constexpr int dashboardHeight=99;
Str roundLabel(const Str& name,int width){
    if(widthOf(name)<=width)return name;
    Str out=name;
    for(auto& entry:std::initializer_list<std::pair<const char*,const char*>>{
        {"бронебойные","ББ"},{"экспансивные","ЭКС"},{"зажигательные","заж."},{"патроны","пат."},
        {"энергетическая","эн."},{"батарейка","бат."},{"калибра","кал."},
        {"Armor Piercing","AP"},{"Hollow Point","JHP"},{"Incendiary","Inc."},{"Energy Cell","EC"},
        {"Micro Fusion Cell","MFC"},{"No. 1","No.1"},{"Cartridges","rds."},{"Rounds","rds."}}){
        auto pos=out.find(entry.first);
        if(pos!=Str::npos)out.replace(pos,std::strlen(entry.first),entry.second);
    }
    if(widthOf(out)>width){
        auto space=out.find_last_of(" ");
        if(space!=Str::npos){
            Str suffix=out.substr(space+1);
            if(suffix=="ББ" || suffix=="ЭКС" || suffix=="п" || suffix=="заж." || suffix=="(ББ)" ||
               suffix=="AP" || suffix=="JHP" || suffix=="FMJ" || suffix=="EC" || suffix=="MFC")return suffix;
        }
    }
    return ellipsis(out,width);
}
void paintArm(Panel& p,Rect r,const Arm& arm){
    auto& c=p.surface.raster;
    auto a=Act{Verb::Hand,arm.side};
    auto info=arm.current();
    bool ok=!arm.blocked && (!arm.active || affordable(info.cost));
    p.add(r,a,handHint(arm),!arm.blocked);
    Rect grip{r.x,r.y,r.w,arm.cap?r.h-21:r.h};
    c.socket(grip);
    Rect picture{grip.x+11,grip.y+8,grip.w-22,grip.h-16};
    if(!arm.active)c.dim(grip.inner(6));
    if(arm.fid>0)c.fit(arm.fid,picture,145);
    else c.fit(artBase+39,picture);
    if(!ok)c.dim(picture);
    if(arm.active)c.rim(grip.inner(4),158,162);
    if(p.over==a || p.pressed==a)c.rim(grip.inner(5),p.pressed==a?amber:cream,brass);
    // The lamp, recess and stamped hand identify the active weapon. Its full
    // name stays in the tooltip instead of repeating across two small bays.
    c.rim({r.x+9,r.y+8,9,9},ink,121);
    c.fill({r.x+10,r.y+9,7,7},207);
    if(arm.active)c.decal(83,r.x+11,r.y+10);
    c.text({r.right()-23,r.y+6,17,15},arm.side?tr("П","R"):tr("Л","L"),arm.active?cream:222,1,true);
    if(arm.cap){
        Act ammoId{Verb::Magazine,arm.side};
        Rect tray{r.x,r.bottom()-22,r.w,22};
        c.slit(tray);
        Str n=statsPair(arm.loaded,arm.reserve);
        int size=std::min(tray.w-14,widthOf(n)+4);
        auto tone=p.over==ammoId?cream:arm.loaded?(arm.active?green:soft):amber;
        int labelW=tray.w-size-11;
        c.text({tray.x+6,tray.y+1,labelW,20},roundLabel(arm.round,labelW),tone);
        c.text({tray.right()-size-6,tray.y+1,size,20},n,tone,2);
        p.add(tray,ammoId,arm.round+tr("    В магазине ","    Loaded ")+statsPair(arm.loaded,arm.cap)+tr("    В запасе ","    In reserve ")+num(arm.reserve)+tr("    Выбор патронов","    Choose ammo"));
    }
}
struct Dashboard {
    DisplayLog monitor;
    Arm hands[2];
    int offset=0,moveCost=0,moveExtra=0;
    int reviewCost(Act a){
        if(a.v==Verb::Trigger && a.n==Bag)return inventoryCost();
        if(a.v==Verb::Hand && a.n==activeHand())return hands[a.n].current().cost;
        if(a.v==Verb::ShowModes)return hands[activeHand()].current().cost;
        if(a.v==Verb::Attack)for(auto& attack:hands[activeHand()].modes)if(attack.mode==a.n)return attack.cost;
        if(a.v==Verb::Magazine || a.v==Verb::Rounds)return game::item_mp_cost(player(),6+(a.v==Verb::Magazine?a.n:a.pane),0);
        if(a.v==Verb::HotSlot)return quickCost(shortcut(player(),a.n));
        return a.v==Verb::None?moveCost:0;
    }
    bool tools=false,modesOpen=false;
    int modeSide=-1;
    void navigation(Panel& p,Rect r){
        int ids[]={Bag,Skills,Pip};
        const char* titles[]={tr("Вещи","Items"),tr("Навыки","Skills"),tr("Пип-Бой","Pip-Boy")};
        for(int n=0;n<3;++n){
            int id=ids[n],cost=id==Bag?inventoryCost():0;
            auto caption=cost?Str(titles[n])+" "+num(cost):titles[n];
            Rect button{r.x,r.y+n*r.h/3,r.w,(n+1)*r.h/3-n*r.h/3-1};
            if(id==Pip && inFight()){
                p.keycap(button,{Verb::ShowTools},tr("Меню","Menu"),tr("Карта, персонаж и меню игры","Map, character and game menu"),tools);
            }else p.keycap(button,{Verb::Trigger,id},caption,priceHint(keyHint(id),cost),
                id==Pip && quests.unread>0,affordable(cost));
        }
    }
    void commandsPanel(Panel& p){
        auto& c=p.surface.raster;
        c.body({0,0,c.w,c.h});
        p.header({17,15,c.w-72,27},tr("Управление","Commands"));
        p.keycap({c.w-53,15,36,27},{Verb::Cancel},"X",tr("Закрыть","Close"));
        const int actions[]={Character,AreaMap,Orders,Wait,ToggleBelt,0};
        const char* labels[]={tr("Персонаж","Character"),tr("Карта местности","Local map"),tr("Команды отряду","Party commands"),tr("Отдых","Rest"),tr("Быстрые слоты","Quick slots"),tr("Меню игры","Game menu")};
        for(int i=0;i<6;i++){
            int cmd=actions[i];
            bool on=!inFight() || (cmd!=AreaMap && cmd!=Wait && cmd!=Orders);
            Rect r{18,47+i*32,c.w-36,31};
            Act a{Verb::Trigger,cmd};
            auto text=cmd?keys.name(cmd):"Esc";
            c.plate(r);
            if(on && p.over==a)c.rim(r.inner(2),sand,223);
            c.text({r.x+13,r.y+2,r.w-123,27},labels[i],on?(p.over==a?cream:brass):209,0,true);
            c.text({r.right()-105,r.y+2,90,27},ellipsis(text,90),on?soft:209,2,true);
            p.add(r,a,on?(cmd?keyHint(cmd):tr("Меню игры   [Esc]","Game menu   [Esc]")):tr("Недоступно во время боя","Unavailable in combat"),on);
        }
    }
    void modeSwitch(Panel& p,Rect r){
        auto& hand=hands[activeHand()];auto& c=p.surface.raster;
        auto selected=hand.current();
        Act trigger{Verb::ShowModes};
        bool open=modesOpen && hand.side==modeSide;
        bool valid=!hand.blocked && !hand.modes.empty();
        Str mode=valid?selected.name:tr("Недоступно","Unavailable");
        if(selected.mode==2 || selected.mode==4)mode=tr("Прицельный","Aimed");
        int cost=valid?selected.cost:0;
        bool refill=hand.cap>0 && hand.loaded<hand.cap && !hand.blocked;
        Rect knob{r.x,r.y,r.w,refill?r.h-30:r.h};
        c.panel(119,{0,0,86,32},knob,6,6);
        if(open || p.over==trigger)c.rim(knob.inner(3),open?amber:sand,76);
        int cy=knob.cy();
        c.text({knob.x+4,cy-19,knob.w-8,19},mode,valid?cream:209,1,true);
        if(valid){
            Rect meter{knob.cx()-30,cy+1,60,18};c.slit(meter);
            c.text(meter,num(cost)+tr(" ОД"," AP"),affordable(cost)?soft:amber,1);
            if(hand.modes.size()>1){
                int dx=knob.right()-16;
                for(int y=0;y<4;++y)c.fill({dx+y,meter.cy()-2+y,7-2*y,1},brass);
            }
        }
        Str hint=valid?priceHint(selected.name+"   /   "+hand.name,cost)+tr("\nЛКМ  /  Режимы\nПКМ  /  Сменить","\nClick  /  All modes\nRight-click  /  Cycle")+keys.hint(ChangeMode):tr("Рука недоступна","Hand disabled");
        p.add(knob,trigger,hint,valid && hand.modes.size()>1);
        if(refill){
            int price=game::item_mp_cost(player(),6+hand.side,0);
            auto caption=Str(tr("Зарядить","Reload"))+(inFight()?" "+num(price):"");
            auto action=Act{Verb::Attack,5,hand.side};
            p.keycap({r.x,r.bottom()-29,r.w,28},action,caption,
                priceHint(tr("Перезарядка","Reload")+keys.hint(Reload),price),false,affordable(price));
        }
    }
    void modes(Panel& p){
        auto& c=p.surface.raster;
        auto& hand=hands[activeHand()];
        c.body({0,0,c.w,c.h});
        p.header({16,14,c.w-68,30},hand.name);
        p.keycap({c.w-51,14,34,30},{Verb::Cancel},"X",tr("Закрыть","Close"));
        int y=48;
        for(auto& attack:hand.modes){
            Act a{Verb::Attack,attack.mode,hand.side};
            Rect r{17,y,c.w-34,33};
            c.plate(r);
            if(hand.mode==attack.mode)c.decal(83,r.x+9,r.cy()-2);
            bool ok=affordable(attack.cost);
            if(p.over==a)c.rim(r.inner(2),sand,223);
            c.text({r.x+21,r.y+1,r.w-98,31},attack.name,ok?(p.over==a?cream:brass):210,0,true);
            c.text({r.right()-72,r.y+1,59,31},num(attack.cost)+tr(" ОД"," AP"),ok?soft:amber,2,true);
            p.add(r,a,priceHint(attack.name,attack.cost),ok);
            y+=34;
        }
    }
    void combat(Panel& p,Rect r){
        auto& c=p.surface.raster;
        bool fight=inFight(),yours=worldInputAllowed();
        int cmd=fight?EndTurn:Fight;
        Act a{Verb::Trigger,cmd};
        Rect push{r.x,r.y,r.w,r.h-31};
        c.panel(119,{0,0,86,32},push,6,6);
        c.part(16,{211,1,34,33},{push.cx()-17,r.y+3,34,33});
        if(!yours || p.pressed==a)c.decal(7,push.cx()-11,r.y+10);
        c.text({push.x+4,push.y+34,push.w-8,18},!yours?tr("ОЖИД.","WAIT"):fight?tr("ХОД","TURN"):tr("БОЙ","COMBAT"),p.over==a?cream:yours?brass:209,1,true);
        p.add(push,a,keyHint(cmd),yours);
        Rect lower{r.x,r.bottom()-29,r.w,28};
        if(fight)p.keycap(lower,{Verb::Trigger,EndFight},tr("Конец","End"),keyHint(EndFight),false,yours);
        else p.keycap(lower,{Verb::ShowTools},tr("Меню","Menu"),tr("Карта, персонаж, отряд и меню игры","Map, character, party and game menu"),tools);
    }
    void draw(Panel& p,Act hovered={}){
        auto& c=p.surface.raster;
        int w=c.w;
        p.areas.clear();hands[0].read(0);hands[1].read(1);
        int nav=limit(w/11,74,91);
        int health=limit(w/7,127,154);
        int area=limit(w*28/100,218,342);
        int modesW=limit(w/8,100,139),combatW=limit(w/12,70,91);
        int dock=area+nav+health+9;
        int armW=(w-dock-modesW-combatW-11)/2;
        c.panel(72,{0,0,188,67},{0,0,w,c.h},7,8);
        c.part(16,{246,0,195,8},{4,0,w-8,8},false,true);
        c.part(16,{0,94,201,5},{0,c.h-5,w,5},false,true);
        {TextSize logSize(std::min(textPercent,125));monitor.draw(p,{0,0,area,c.h});}
        TextSize narrowText(w<1000?100:std::min(110,textPercent));
        navigation(p,{area+2,7,nav,87});
        vitals(p,{area+nav+5,6,health,87},reviewCost(hovered.v==Verb::None?p.over:hovered),moveExtra);
        for(int n=0;n<2;++n)paintArm(p,{dock+armW*n,6,armW-1,88},hands[n]);
        modeSwitch(p,{dock+armW*2+2,7,modesW,86});
        combat(p,{w-combatW-6,7,combatW,86});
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
        p.keycap({c.w-45,13,30,30},{Verb::Cancel},"X",tr("Закрыть","Close"));
        c.glass({15,45,c.w-30,c.h-62});
        if(!n)c.text({28,56,c.w-56,c.h-90},tr("Нет подходящих патронов","No matching ammo"),amber,1);
        for(int i=offset;i<std::min(n,offset+per);++i){
            auto& row=ammoRows[i];
            Rect line{30,57+(i-offset)*49,c.w-60,47};
            Act cmd{Verb::Rounds,row.id,side};
            if(p.over==cmd)c.rim(line,olive,soft);
            c.fit(row.fid,{33,line.y+4,54,37},115);
            bool swap=gun && !row.matches && gun->item.ammoPid!=row.id && game::item_w_can_unload(gun);
            bool ok=affordable(cost) && (swap || (row.matches && arm.loaded<arm.cap));
            auto name=row.name+"   x"+num(row.amount)+(swap?tr("    /    Заменить","    /    Replace"):"");
            c.text({91,line.y+2,line.w-66,19},name,ok?green:sand);
            Str help=ok?row.details+((cost>0)?"    "+num(cost)+tr(" ОД"," AP"):Str{}):
                !affordable(cost)?tr("Не хватает ОД","Not enough AP"):arm.loaded==arm.cap?tr("Магазин полон","Fully loaded"):(!row.matches?tr("Сначала разрядите оружие","Unload the weapon first"):tr("Не хватает ОД","Not enough AP"));
            c.text({91,line.y+22,line.w-66,21},help,ok?soft:amber);
            if(arm.pid==row.id)c.decal(83,line.right()-9,line.cy()-2);
            p.add(line,cmd,priceHint(row.name+"    "+row.details,cost),ok);
        }
        if(n>per)c.text({34,c.h-35,c.w-68,17},statsPair(offset+per,n),brass,2);
    }
};
} // namespace refit
