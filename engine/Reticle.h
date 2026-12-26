// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace refit {
// Never ask the AI to simulate a burst for the purpose of a warning.
// The AI's spray routine consumes the combat RNG even on a dry run.
struct FiringLine {
    static bool nearTrajectory(Point a,Point target,Point ally,int maxRange,int distance,bool burst){
        // Undo the vertical compression of the isometric projection.
        double dx=target.x-a.x,dy=2.0*(target.y-a.y);
        double x=ally.x-a.x,y=2.0*(ally.y-a.y);
        double length=dx*dx+dy*dy;
        if(length<1.0)return false;
        double t=(x*dx+y*dy)/length;
        if(t<=0 || t>std::max(1.0,double(maxRange)/std::max(1,distance)))return false;
        double deviation=std::abs(x*dy-y*dx)/std::sqrt(length);
        return deviation<=(burst?17.0+std::min(38.0,t*std::sqrt(length)*0.14):10.0);
    }
    bool unsafe(Obj* user,Obj* target,Obj* gun,int hit){
        if(!user || !target || !gun || !target->IsCritter() || game::item_get_type(gun)!=weapon)return false;
        if(sameSide(user,target))return true;
        int range=game::item_w_range(user,hit);
        if(range<2)return false;
        int anim=game::item_w_anim_weap(gun,static_cast<fo::AttackType>(hit));
        bool burst=anim==46 || anim==47;
        int radius=game::item_w_area_damage_radius(gun,hit);
        int distance=game::obj_dist(user,target);
        bool hazard=false;
        auto test=[&](Obj* ally){
            if(hazard || !isParticipant(ally) || !sameSide(user,ally))return;
            if(ally!=user && !seeActor(ally))return;
            if(radius>0 && game::obj_dist(target,ally)<=radius){
                auto* wall=obstruction(target,ally->tile,true);
                if(!wall || wall==ally){hazard=true;return;}
            }
            if(ally==user || game::obj_dist(user,ally)>range)return;
            if(nearTrajectory(hexPos(user->tile),hexPos(target->tile),hexPos(ally->tile),range,distance,burst)){
                auto* wall=obstruction(user,ally->tile,true);
                if(!wall || wall==ally || wall->IsCritter())hazard=true;
            }
        };
        for(auto* ally:party())test(ally);
        combatants([&](Obj* who,int){test(who);});
        return hazard;
    }
    Obj* targetAt(int x,int y){
        Obj* target=nullptr;
        int best=-1;
        auto consider=[&](Obj* q){
            if(q==player() || !seeActor(q) || !spriteHit(q,x,y))return;
            int depth=actorRect(q).bottom();
            if(depth>best){target=q;best=depth;}
        };
        for(auto* q:party())consider(q);
        combatants([&](Obj* q,int){consider(q);});
        return target;
    }
    bool draw(FieldWindows& p){
        if(!inFight() || world::gmouse_3d_current_mode!=2 || p.hover!=Dock::None || !worldInputAllowed())return false;
        auto* target=targetAt(p.x,p.y);
        if(!target)return false;
        Arm arm;arm.read(activeHand());
        if(!arm.isWeapon || !arm.it || !unsafe(player(),target,arm.it,arm.current().hit))return false;
        // 1.02d's 3D cursor object. Only recolor its nontransparent pixels.
        auto* cursor=reinterpret_cast<Obj*>(world::getInt(0x596C70));
        if(cursor && cursor->artFid==artBase+251){
            contour(cursor,amber,true);
        }else{
            auto& f=sprites.get(artBase+251);
            if(f.data.empty())return false;
            int w=f.width*lens.transform.zoom/100,h=f.height*lens.transform.zoom/100;
            for(int y=0;y<h;++y)for(int x=0;x<w;++x)
                if(f.data[(y*f.height/h)*f.width+x*f.width/w])lens.marks.pixel(p.x-w/2+x,p.y-h/2+y,amber);
        }
        return true;
    }
};
struct Tactics {
    InitiativeLine order;
    RangePreview range;
    DamageStream numbers;
    FiringLine reticle;
    DWORD last=0;
    bool combat=false;
    void reset(bool keepDamage=false){
        if(!keepDamage)numbers.reset();
        order=InitiativeLine{};range.invalidate();combat=false;last=0;
    }
    void update(FieldWindows& pane,Dashboard& bar,int bottom,bool hidden){
        if(!lens.live)return;
        auto now=nowMs();
        if(combat && !inFight()){reset();pane.hide(Dock::Turns);}
        bool repaint=combat!=inFight() || pane.changed || now-last>=35;
        combat=inFight();
        auto& glow=objectsMenu.labels;
        bool interacting=glow.outline.on(option(OutlineMode)) || keys.held(Labels) || objectsMenu.open();
        if(!repaint || (!combat && !lens.painted && !interacting && pane[Dock::Labels].areas.empty()))return;
        last=now;
        lens.clear();
        int old=bar.moveCost,extra=bar.moveExtra;
        bar.moveCost=bar.moveExtra=0;
        if(!hidden && combat){
            bool marks=range.draw(pane,bar,bottom);
            marks|=numbers.update(now);
            marks|=reticle.draw(pane);
            if(pane.over.v==Verb::Turn){
                if(auto* actor=order.find(pane.over.n))contour(actor,green);
            }
            if(marks)lens.painted=lens.dirty=true;
        }
        if(!hidden)objectsMenu.paintOnMap(pane,bottom);
        else pane[Dock::Labels].areas.clear();
        if(old!=bar.moveCost || extra!=bar.moveExtra)pane.changed=true;
    }
};
Tactics tactics;
} // namespace refit
