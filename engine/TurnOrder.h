// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace refit {
struct Fighter {
    Obj* who=nullptr;
    int order=0;
    bool ally=false,active=false,done=false;
    Str label()const{
        auto h=nameOf(who);
        if(active)return h+tr("    /    Сейчас","    /    Acting");
        return done?h+tr("    /    Ход завершён","    /    Finished"):h;
    }
    Str detail()const{
        auto info=label();
        if(ally || game::perk_level(player(),fo::PERK_bonus_awareness)>0){
            info+=tr("    ОЗ ","    HP ")+statsPair(who->critter.health,stat(who,7));
            auto gun=equipment(who);
            if(!gun.empty())info+="    "+gun;
            if(ally)info+=tr("    ОД ","    AP ")+num(who->critter.movePoints);
        }
        return info;
    }
};
struct InitiativeLine {
    std::vector<Fighter> entries;
    int selected=0,offset=0,visible=0,last=-1;
    void collect(){
        entries.clear();selected=-1;
        int active=-1;
        auto* turn=world::combat_turn_obj;
        if(!turn && (sfall::GetLoopFlags()&sfall::PCOMBAT))turn=player();
        combatants([&](Obj* who,int index){
            if(who==turn)active=index;
            if(!seeActor(who))return;
            entries.push_back({who,index,sameSide(player(),who),who==turn,false});
        });
        if(entries.empty() && player())entries.push_back({player(),0,true,player()==turn,false});
        for(int i=0;i<int(entries.size());++i){
            auto& r=entries[i];
            if(r.active)selected=i;
            r.done=active>=0 && r.order<active;
        }
    }
    void show(FieldWindows& p){
        if(!inFight() || !option(Initiative) || field.ammoMenu>=0){
            entries.clear();last=-1;p.hide(Dock::Turns);return;
        }
        collect();
        if(entries.empty() || (entries.size()==1 && entries.front().who==player())){
            last=-1;visible=offset=0;p.hide(Dock::Turns);return;
        }
        int z=fieldZoom(),count=int(entries.size());
        // A long fight must not turn into a second full-width dashboard.
        int step=103,cap=limit((screenW()*750/z-70)/step,2,7);
        visible=std::min(cap,count);
        int active=selected<0?-1:int(entries[selected].who->id);
        if(last!=active){offset=std::max(0,selected-visible/2);last=active;}
        offset=limit(offset,0,std::max(0,count-visible));
        int margin=count>visible?33:9,w=margin*2+step*visible,h=68;
        int tw=w*z/1000;
        p.paint(Dock::Turns,{(screenW()-tw)/2,2,tw,h*z/1000},w,h,[&](Panel& line){
            auto& c=line.surface.raster;
            TextSize tight(100);
            c.metal({0,0,w,h});
            if(count>visible){
                line.keycap({4,6,28,56},{Verb::TurnPage,-1},"<",tr("Назад","Back"),false,offset>0);
                line.keycap({w-32,6,28,56},{Verb::TurnPage,1},">",tr("Далее","Next"),false,offset+visible<count);
            }
            for(int i=0;i<visible;++i){
                auto& row=entries[i+offset];
                int x=margin+step*i;
                auto a=Act{Verb::Turn,row.who->id};
                Rect card{x,4,step-2,h-8};
                c.plate(card);
                bool hot=line.over==a;
                portrait(c,row.who,{x+4,8,37,39},row.active,hot);
                c.slit({x+42,10,55,20});
                c.text({x+42,10,55,20},row.ally?tr("СВОЙ","ALLY"):tr("ЧУЖОЙ","FOE"),row.ally?green:amber,1);
                c.text({x+40,31,58,15},row.active?tr("ХОД","TURN"):row.done?tr("ПРОШЁЛ","DONE"):tr("ЖДЁТ","WAIT"),row.active?cream:sand,1,true);
                c.text({x+5,46,step-11,15},nameOf(row.who),cream,1,true);
                if(row.done)c.dim(card.inner(3));
                if(row.active || hot)c.rim(card.inner(1),hot?cream:amber,brass);
                line.add(card,a,row.detail()+tr("    ЛКМ    Показать на карте","    Click to center on map"));
            }
        });
        // The layout holds only ids until the next tick. Do not carry a live
        // pointer into a later turn, where a critter may already have died.
        entries.clear();
    }
    Obj* find(int id){
        Obj* result=nullptr;
        combatants([&](Obj* who,int){if(who->id==id && seeActor(who))result=who;});
        return result;
    }
    void click(Act a){
        if(a.v==Verb::TurnPage)offset+=a.n;
        if(a.v==Verb::Turn)if(auto* who=find(a.n))camera.focus(who,true);
    }
};
struct DamageNote {int id=-1,tile=0,amount=0;DWORD start=0;int head=52;};
struct DamageStream {
    struct State {int tile=0,hp=0;};
    std::unordered_map<int,State> seen;
    std::deque<DamageNote> recent;
    void reset(){seen.clear();recent.clear();}
    void record(Obj* who,int n,DWORD now){
        if(n<=0 || !who || !seeActor(who))return;
        if(!recent.empty() && recent.back().id==who->id && now-recent.back().start<95){
            recent.back().amount+=n;return;
        }
        if(recent.size()>=30)recent.pop_front();
        recent.push_back({int(who->id),int(who->tile),n,now,limit(hexPos(who->tile).y-actorRect(who).y,18,160)});
    }
    bool update(DWORD now){
        if(!inFight() || !option(DamageNumbers)){reset();return false;}
        auto list=std::move(seen);seen.clear();
        // Track final HP, including a last hit leaving a corpse. Never use
        // damage estimates from a to-hit preview as an actual event.
        if(world::combat_list && world::list_com<2048)for(unsigned i=0;i<world::list_com;++i){
            auto* actor=world::combat_list[i];
            if(!actor || !actor->IsCritter() || !seeActor(actor))continue;
            int hp=actor->critter.health;
            if(auto it=list.find(actor->id);it!=list.end() && it->second.hp>hp)
                record(actor,it->second.hp-hp,now);
            if(!actor->critter.IsDead())seen[actor->id]={int(actor->tile),hp};
        }
        while(!recent.empty() && now-recent.front().start>=1040)recent.pop_front();
        if(recent.empty())return false;
        Font type(103);TextSize size(std::min(150,textPercent));
        std::vector<Rect> used;
        for(auto& n:recent){
            auto pos=mapCell(n.tile);
            auto msg="-"+num(n.amount);int w=widthOf(msg)+6;
            Rect r{pos.x-w/2,pos.y-n.head*lens.transform.zoom/100-fontHeight()-12-int(now-n.start)/24,w,fontHeight()+4};
            for(auto& b:used)if(intersects(b,r))r.y=b.y-r.h-2;
            if(r.y<3)r.y=3;
            lens.marks.text({r.x+1,r.y+2,r.w,r.h},msg,black,1);
            lens.marks.text(r,msg,now-n.start<150?cream:red,1,true);
            used.push_back(r);
        }
        return true;
    }
};
} // namespace refit
