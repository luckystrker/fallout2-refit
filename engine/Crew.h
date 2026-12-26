// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace refit {
bool readyGun(Obj* member,Obj* it){
    if(!it || game::item_get_type(it)!=weapon || !game::item_w_max_ammo(it) || it->item.charges)return true;
    return !cartridges(member,it).empty();
}
Str equipment(Obj* who){
    Obj* a=handItem(who,1),*b=handItem(who,0);
    if(!a && !b)return tr("Без оружия","Unarmed");
    return (a?nameOf(a):Str{})+(a && b?"   /   ":"")+(b?nameOf(b):Str{});
}
Str issues(Obj* who,bool brief){
    Str state;
    auto add=[&](Str s){if(!state.empty())state+="  ";state+=s;};
    if(!who->critter.IsActiveNotDead())add(brief?tr("БЕЗ СОЗН.","OUT COLD"):tr("Не может действовать","Unable to act"));
    if(who->critter.poison>0)add(brief?tr("ЯД","PS"):tr("Яд ","Poison ")+num(who->critter.poison));
    if(who->critter.rads>=100)add(brief?tr("РД","RD"):tr("Облучение ","Radiation ")+num(who->critter.rads));
    if(auto injury=injuries(who);!injury.empty())add(brief?tr("ТР","IN"):injury);
    if(!addictions(who).empty())add(brief?tr("ЗВ","AD"):tr("Зависимость","Addiction"));
    if(spare(who)<0)add(brief?tr("ВЕС","WT"):tr("Перегруз ","Overloaded ")+num(-spare(who)));
    if(!readyGun(who,handItem(who,1)) || !readyGun(who,handItem(who,0)))add(brief?tr("ПАТР.","AMMO"):tr("Нет боеприпасов","Out of ammo"));
    return state;
}
Str companionHint(Obj* who){
    Str info=nameOf(who)+tr("  /  ОЗ ","  /  HP ")+statsPair(who->critter.health,stat(who,7));
    if(field.targetSlot>=0){
        auto reach=medicineReach(who);
        info+="\n"+shortcut(player(),field.targetSlot).title;
        return info+"\n"+(reach==Reach::Ready?tr("ЛКМ  /  Применить","Click  /  Use"):reachNotice(reach));
    }
    info+="\n"+equipment(who)+tr("\nВес ","\nWeight ")+statsPair(burden(who),stat(who,12));
    auto warning=issues(who,false);
    if(!warning.empty())info+="\n"+warning;
    return info+tr("\nЛКМ  /  Инвентарь\nПКМ  /  Карточка","\nClick  /  Inventory\nRight-click  /  Character sheet");
}
// Read a still from the game's neutral fidget, never from the live dialogue
// surface. The same party prototype survives changes to the armor and weapon.
// Keep the neutral head centered on the eyes, including the offset Sulik FRM.
int faceArt(int pid){
    int id=pid==16777313?8:pid==16777377?1:pid==16777376?2:0;
    return id?(8<<24)|(4<<16)|(1<<12)|id:-1;
}
Rect headCrop(int id,const Frame& f,int w,int h){
    if(w<=0 || h<=0 || !f.width || !f.height)return {};
    int pct=id==8?55:id==1?52:50;
    int center=f.width*pct/100;
    int height=f.height*(id==1?100:91)/100;
    int span=std::min(f.width,(height*w+h/2)/h);
    return {limit(center-span/2,0,f.width-span),0,span,height};
}
// Downsampling a large close-up to a 27 px initiative icon can drop entire
// eyes at nearest-neighbor scale. Average the coverage in RGB once per size.
// Avoid the cycling palette entries when selecting the nearest opaque color.
Frame reduceFace(const Frame& source,Rect crop,int w,int h){
    Frame out;out.width=w;out.height=h;out.data.resize(w*h);
    for(int y=0;y<h;y++)for(int x=0;x<w;x++){
        int top=crop.y+y*crop.h/h,left=crop.x+x*crop.w/w;
        int bottom=crop.y+(y+1)*crop.h/h,right=crop.x+(x+1)*crop.w/w;
        int r=0,g=0,b=0,n=0;
        for(int v=top;v<bottom;++v)for(int u=left;u<right;++u){
            Byte idx=source.data[v*source.width+u];
            if(!idx)continue;
            auto rgb=world::cmap[idx];r+=rgb.R;g+=rgb.G;b+=rgb.B;++n;
        }
        if(!n || 2*n<(bottom-top)*(right-left))continue;
        r=(r+n/2)/n;g=(g+n/2)/n;b=(b+n/2)/n;
        int best=INT_MAX;
        for(int i=1;i<=228;++i){
            auto rgb=world::cmap[i];int dr=r-rgb.R,dg=g-rgb.G,db=b-rgb.B;
            int d=3*dr*dr+5*dg*dg+2*db*db;
            if(d<best){best=d;out.data[y*w+x]=Byte(i);}
        }
    }
    return out;
}
bool dialoguePortrait(Canvas& c,int pid,Rect dst){
    auto fid=faceArt(pid);
    if(fid<0 || dst.w<=0 || dst.h<=0 || dst.w>120 || dst.h>150)return false;
    using Key=unsigned long long;
    static std::map<Key,Frame> cache;
    Key key=unsigned(fid)|(Key(dst.w)<<32)|(Key(dst.h)<<48);
    auto found=cache.find(key);
    if(found==cache.end()){
        auto& src=sprites.get(fid);
        if(src.width<48 || src.height<48 || src.height>1024 || src.width>2048)return false;
        auto crop=headCrop(fid&4095,src,dst.w,dst.h);
        if(crop.w<dst.w || crop.h<dst.h)return false;
        if(cache.size()>=36)cache.clear();
        found=cache.emplace(key,reduceFace(src,crop,dst.w,dst.h)).first;
    }
    c.patch(found->second,{0,0,dst.w,dst.h},dst,true);
    return true;
}
void portrait(Canvas& c,Obj* who,Rect r,bool active,bool hot){
    c.socket(r);
    Rect face=r.inner(6);
    c.fill(face,100);
    if(who && !dialoguePortrait(c,who->protoId,face)){
        // Companions without a talking head and modded critters keep their
        // own sprite. Leave space above the silhouette and preserve its aspect.
        auto& f=sprites.get(bodyArt(who),3);
        if(f.width && f.height && face.w>1 && face.h>2){
            bool wide=f.width*5>f.height*4;
            int top=wide?f.height:std::min(f.height,std::max(22,f.height/2));
            int span=wide?f.width:std::min(f.width,std::max(1,top*face.w/face.h));
            double scale=std::min(double(face.w)/span,double(face.h-2)/top);
            int width=std::max(1,int(span*scale)),height=std::max(1,int(top*scale));
            c.patch(f,{(f.width-span)/2,0,span,top},{face.cx()-width/2,face.bottom()-height,width,height},true);
        }
    }
    if(active || hot)c.rim(r.inner(2),hot?cream:amber,active?brass:olive);
}
bool showGrowth=false;
struct CrewPanel {
    int page=0,member=-1,tab=0,step=0,skip=0,items=0;
    bool commandsOpen=false;
    DWORD pauseUntil=0;
    void closeDetails(FieldWindows& pane){
        member=-1;pane.hide(Dock::Member);tab=0;step=skip=0;
    }
    bool close(FieldWindows& pane){
        if(member!=-1){closeDetails(pane);return true;}
        if(commandsOpen){commandsOpen=false;pane.hide(Dock::Orders);return true;}
        return false;
    }
    void toggle(FieldWindows& pane){
        closeDetails(pane);
        commandsOpen=!commandsOpen;
        if(!commandsOpen)pane.hide(Dock::Orders);
        pane.changed=true;
    }
    void stripe(Panel& p,Obj* who,Rect r){
        auto& c=p.surface.raster;
        bool active=who==player() && (!inFight() || (sfall::GetLoopFlags()&sfall::PCOMBAT));
        auto id=Act{Verb::Portrait,who->id};
        bool hot=p.over==id;
        int hp=who->critter.health,max=stat(who,7);
        Str warnings=issues(who,true);
        c.metal(r);
        if(active)c.rim(r.inner(1),amber,brass);
        portrait(c,who,{r.x+4,r.y+4,43,53},active,hot);
        int x=r.x+50,w=r.w-56;
        c.text({x,r.y+3,w,15},nameOf(who),hot?cream:brass,0,true);
        segments(c,{x-2,r.y+19,w+4,13},hp,max);
        c.text({x,r.y+32,w,13},statsPair(hp,max),cream,0,true);
        if(inFight())c.text({x,r.y+32,w,13},num(std::max(0L,who->critter.movePoints))+tr(" ОД"," AP"),active?green:sand,2,true);
        if(field.targetSlot>=0){
            auto reach=medicineReach(who);
            const char* label=reach==Reach::Ready?tr("ПРИМЕНИТЬ","USE"):
                reach==Reach::Distant?tr("ДАЛЕКО","TOO FAR"):tr("НЕДОСТУПНО","BLOCKED");
            c.text({x,r.y+45,w,13},label,reach==Reach::Ready?green:amber,0,true);
        }else if(!warnings.empty())c.text({x,r.y+45,w,13},warnings,amber,0,true);
        else if(active)c.decal(83,x+2,r.y+48);
        else c.text({x,r.y+45,w,13},tr("Вес  ","Weight  ")+statsPair(burden(who),stat(who,12)),sand,0,true);
        p.add(r,id,companionHint(who));
    }
    void toolbar(Panel& p,const std::vector<Obj*>& members,int visible){
        auto& c=p.surface.raster;int n=int(members.size());
        page=limit(page,0,std::max(0,n-visible));
        TextSize fit(100);
        for(int j=0;j<visible;++j)stripe(p,members[j+page],{0,60*j,c.w,60});
        int y=visible*60;
        bool more=visible<n;
        if(more){
            p.keycap({0,y,30,26},{Verb::SquadPage,-1},"<",tr("Выше","Up"),false,page>0);
            p.keycap({c.w-30,y,30,26},{Verb::SquadPage,1},">",tr("Ниже","Down"),false,page+visible<n);
        }
        int x=more?30:0;
        if(inFight() || field.targetSlot>=0){
            c.slit({x,y,c.w-x*2,26});
            c.text({x+6,y+3,c.w-x*2-12,19},field.targetSlot>=0?tr("ЦЕЛЬ","TARGET"):tr("ОТРЯД","PARTY"),field.targetSlot>=0?amber:green,1);
        }else p.keycap({x,y,c.w-x*2,26},{Verb::TeamMenu},tr("Приказы","Orders"),keyHint(Orders),commandsOpen);
    }
    void group(Panel& p){
        auto& c=p.surface.raster;
        c.body({0,0,c.w,c.h});
        p.header({13,12,c.w-54,27},tr("ОТРЯД","PARTY"));
        p.keycap({c.w-41,12,28,27},{Verb::Cancel},"X");
        for(int i=0;i<4;++i){
            int cmd=Gather+i;
            int y=43+i*32;
            p.keycap({14,y,c.w-28,30},{Verb::TeamOrder,cmd},
                Str(commands[cmd].label())+keys.hint(cmd),cmd==HealTeam?tr("Один обычный стимулятор из рюкзака каждого раненого","Each wounded member uses one standard Stimpak from their own pack"):keyHint(cmd));
        }
    }
    void details(Panel& p,Obj* who){
        auto& c=p.surface.raster;int w=c.w;
        c.body({0,0,c.w,c.h});
        p.header({14,14,w-58,30},nameOf(who));
        p.keycap({w-43,14,29,30},{Verb::Cancel},"X",tr("Закрыть карточку","Close character sheet"));
        TextSize fit(std::min(textPercent,110));
        auto plan=showGrowth?growth.plan(who):GrowthPlan{};
        bool agent=who!=protagonist() && !inFight();
        if(!plan.valid() && tab==1)tab=0;
        if(!agent && tab==2)tab=0;
        int tabs=1+int(plan.valid())+int(agent);
        int t=(w-30)/tabs,index=0;
        for(int i=0;i<3;++i){
            if((i==1 && !plan.valid()) || (i==2 && !agent))continue;
            const char* labels[]={tr("Состояние","Status"),tr("Рост","Growth"),tr("Поведение","Behavior")};
            p.keycap({15+t*index++,48,t,26},{Verb::Details,i},labels[i],
                i==1 && !plan.valid()?tr("У этого персонажа нет ступеней роста","This character has no growth stages"):"",i==tab,
                i==0 || (i==1?plan.valid():agent));
        }
        c.glass({14,77,w-28,c.h-91});
        int x=32,y=93;
        if(tab==1){
            int level=growth.stage(who),max=int(plan.steps.size());
            c.text({x,y,w-64,21},tr("Ступень ","Stage ")+statsPair(level,max)+tr("    Герой от ур. ","    Player lvl ")+num(plan.minLevel),green);
            c.text({x,y+22,w-64,21},tr("Цикл роста    ","Growth cycle    ")+num(plan.every)+tr(" ур. вместе"," levels together"),soft);
            if(level>=max){c.text({x,y+67,w-64,45},tr("Все улучшения получены","All upgrades earned"),brass,1);return;}
            step=limit(step,0,max-level-1);
            int next=level+step;
            p.keycap({x,y+48,29,24},{Verb::Growth,-1},"<",tr("Назад","Back"),false,step>0);
            p.keycap({w-x-29,y+48,29,24},{Verb::Growth,1},">",tr("Вперёд","Next"),false,next+1<max);
            c.text({x+35,y+48,w-2*x-70,24},tr("Ступень   ","Stage   ")+num(next+1),cream,1);
            auto values=growth.deltas(who,plan,next);items=int(values.size());
            if(!items)c.text({x,y+84,w-64,20},tr("Нет доступных данных","No data available"),sand,1);
            int per=(c.h-28-y-80)/20;
            skip=limit(skip,0,std::max(0,items-per));
            for(int n=0;n<per && n+skip<items;++n)c.text({x,y+80+n*20,w-70,20},values[n+skip],green);
            if(items>per){
                p.add({x,y+80,w-64,per*20},{Verb::Scroll},tr("Колесо мыши    /    Все изменения","Scroll    /    All changes"));
                c.text({w-86,c.h-49,57,20},statsPair(skip+per,items),brass,2);
            }
        }else if(tab==2){
            int selected=game::ai_get_disposition(who);
            c.text({x,y,w-64,20},tr("Поведение без ручного управления","Behavior under AI control"),brass,1);
            for(int i=0;i<5;++i){
                bool supported=(game::partyMemberHasAIDisposition(who,i)&1)!=0;
                p.keycap({x,y+28+i*33,w-64,31},{Verb::Disposition,i},dispositions[i],
                    supported?tr("Тактика спутника","Companion tactics"):tr("Этот спутник не поддерживает режим","This companion cannot use this mode"),selected==i,supported);
            }
        }else{
            portrait(c,who,{x,y+1,70,91},who==player(),false);
            c.text({x+78,y,w-142,21},tr("ОЗ   ","HP   ")+statsPair(who->critter.health,stat(who,7))+tr("    КБ   ","    AC   ")+num(stat(who,9)),green);
            c.text({x+78,y+22,w-142,21},tr("Вес   ","Weight   ")+statsPair(burden(who),stat(who,12)),spare(who)<0?amber:soft);
            c.text({x+78,y+44,w-142,21},equipment(who),cream);
            c.text({x+78,y+66,w-142,21},tr("ОД    ","AP    ")+num(inFight()?who->critter.movePoints:stat(who,8)),soft);
            Str warn=issues(who,false);
            c.text({x,y+97,w-64,20},warn.empty()?tr("Состояние в норме","Healthy"):warn,warn.empty()?soft:amber);
            const char* names[]={tr("Поговорить","Talk"),tr("Ко мне","Follow"),tr("Отойти","Move away"),tr("Убрать оружие","Holster weapons"),tr("Вылечиться","Heal up"),tr("Поведение","Behavior")};
            if(agent)for(int i=0;i<6;++i){
                int size=(w-64)/2;
                p.keycap({x+(i%2)*size,y+122+(i/2)*28,size-1,27},{Verb::Order,i,who->id},names[i],
                    i==4?tr("Обычный стимулятор из его рюкзака","Use a standard Stimpak from their pack"):"",false,mayOrder(who));
            }else{
                p.keycap({x,y+132,w-64,32},{Verb::Order,int(Order::Inventory),who->id},tr("Инвентарь","Inventory"),keyHint(Bag));
                if(inFight() && who!=player())c.text({x,y+173,w-64,20},tr("В бою доступен только просмотр","View only during combat"),sand,1);
            }
        }
    }
    bool scroll(Dock id,int stepBy){
        if(id==Dock::Crew){page+=stepBy;return true;}
        if(id==Dock::Member && tab==1){skip+=stepBy;return true;}
        return false;
    }
    void show(FieldWindows& p,int bottom){
        auto members=formation();
        if(inFight() && commandsOpen){commandsOpen=false;p.hide(Dock::Orders);}
        if((!inFight() || members.size()==1) && field.targetSlot<0)
            members.erase(std::remove(members.begin(),members.end(),player()),members.end());
        int z=fieldZoom(),w=162;
        int top=std::max(7,turnMargin(z));
        int count=limit((bottom-top-38*z/1000)*1000/z/60,1,7);
        int visible=std::min(count,int(members.size()));
        bool open=option(Portraits) || field.targetSlot>=0 || commandsOpen || member!=-1;
        if(open && visible && !logbook.expanded){
            int h=visible*60+26;
            p.paint(Dock::Crew,{5,top,w*z/1000,h*z/1000},w,h,[&](Panel& l){toolbar(l,members,visible);});
        }else p.hide(Dock::Crew);
        int left=p.exists(Dock::Crew)?p.box(Dock::Crew).right()+2:5;
        if(commandsOpen){
            int aw=302,ah=184;
            int ty=limit(top+(visible*60+26-ah)*z/1000,3,bottom-ah*z/1000);
            p.paint(Dock::Orders,{left,ty,aw*z/1000,ah*z/1000},aw,ah,[&](Panel& l){group(l);});
        }else p.hide(Dock::Orders);
        auto* whom=memberById(member);
        if(whom){
            int dw=366,dh=331;
            int s=std::min(z,(bottom-top-4)*1000/dh);
            p.paint(Dock::Member,{left,limit(top,4,bottom-dh*s/1000),dw*s/1000,dh*s/1000},dw,dh,
                [&](Panel& l){details(l,whom);});
        }else closeDetails(p);
    }
    int inventory(Obj* who){
        if(!who || !worldInputAllowed() || !affordable(inventoryCost()))return -1;
        requestInventory(who);return 'i';
    }
    int action(FieldWindows& p,Gesture g){
        Act a=g.a;
        if(g.drag){
            if(a.v==Verb::HotSlot && g.b.v==Verb::Portrait){
                field.targetSlot=-1;
                Obj* target=memberById(g.b.n);
                if(target && shortcut(player(),a.n).kind==drug)useQuick(a.n,false,target);
            }
            return -1;
        }
        if(a.v==Verb::SquadPage){page+=a.n;return -1;}
        if(a.v==Verb::TeamMenu){toggle(p);return -1;}
        if(a.v==Verb::TeamOrder){
            partyCommand(Command(a.n));
            pauseUntil=nowMs()+9000;close(p);return -1;
        }
        if(a.v==Verb::Portrait){
            auto* who=memberById(a.n);
            if(!who)return -1;
            if(field.targetSlot>=0){
                int slot=field.targetSlot;field.targetSlot=-1;
                if(!g.right)useQuick(slot,false,who);
            }else if(g.right){
                bool same=member==who->id;
                close(p);
                if(!same)member=who->id;
            }else return inventory(who);
            return -1;
        }
        if(a.v==Verb::Details){tab=a.n;skip=step=0;return -1;}
        if(a.v==Verb::Growth){step+=a.n;skip=0;return -1;}
        auto* who=memberById(member);
        if(!who)return -1;
        if(a.v==Verb::Order && a.n==int(Order::Inventory))return inventory(who);
        if(!mayOrder(who))return -1;
        if(a.v==Verb::Disposition && unsigned(a.n)<5 && (game::partyMemberHasAIDisposition(who,a.n)&1)){
            if(game::ai_set_disposition(who,a.n)==0)logbook.add(nameOf(who)+"    /    "+dispositions[a.n]);
        }
        if(a.v==Verb::Order && who->id==a.pane){
            auto order=Order(a.n);
            if(order==Order::Tactics){tab=2;return -1;}
            closeDetails(p);pauseUntil=nowMs()+9000;
            std::unordered_set<int> positions;
            if(order==Order::Talk)game::action_talk_to(player(),who);
            else if(order==Order::Approach || order==Order::MoveAside)reposition(who,order==Order::MoveAside,positions);
            else if(order==Order::Stow)stow(who);
            else if(order==Order::Treat && !treat(who))logbook.add(nameOf(who)+tr("   /   Нет ран или обычного стимулятора","   /   No injuries or no standard Stimpak"),amber);
        }
        return -1;
    }
};
} // namespace refit
