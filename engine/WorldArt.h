// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace refit {
Rect actorRect(Obj* who){
    if(!who)return {};
    fo::BoundRect r;
    game::obj_bound(who,&r);
    return {int(r.x),int(r.y),int(r.offx-r.x+1),int(r.offy-r.y+1)};
}
Rect screenBounds(Obj* item){return lens.transform.project(actorRect(item));}
bool intersects(Rect a,Rect b){
    return a.w>0 && a.h>0 && a.right()>b.x && b.right()>a.x && a.bottom()>b.y && b.bottom()>a.y;
}
const Frame& actorFrame(Obj* who){
    return sprites.get(who->artFid,limit(who->rotation,0,5),limit(who->frm,0,999));
}
bool spriteHit(Obj* who,int mx,int my){
    if(!shown(who))return false;
    Rect r=actorRect(who);auto p=mapMouse(mx,my);
    if(!r.inside(p.x,p.y))return false;
    auto& f=actorFrame(who);
    if(f.data.empty())return false;
    return f.data[(p.y-r.y)*f.height/r.h*f.width+(p.x-r.x)*f.width/r.w]!=0;
}
// Paint contours in the map's palette plane without changing the object's
// own outline field. Existing engine highlighting is restored on key release.
void contour(Obj* who,Byte color,bool solid=false){
    if(!who || !lens.live || !color)return;
    auto& f=actorFrame(who);
    Rect target=screenBounds(who);
    if(f.data.empty() || target.w>1500 || target.h>1500 ||
        !intersects(target,lens.transform.bounds))return;
    auto opaque=[&](int x,int y){
        return x>=0 && x<target.w && y>=0 && y<target.h &&
            f.data[y*f.height/target.h*f.width+x*f.width/target.w]!=0;
    };
    for(int y=-1;y<=target.h;++y)for(int x=-1;x<=target.w;++x){
        bool inner=opaque(x,y);
        if(solid?inner:!inner && (opaque(x-1,y)||opaque(x+1,y)||opaque(x,y+1)||opaque(x,y-1)))
            lens.marks.pixel(target.x+x,target.y+y,color);
    }
    lens.painted=lens.dirty=true;
}
void tag(Canvas& c,Rect box,const Str& name,Byte tone=green,bool hot=false){
    c.fill(box,black);c.rim(box,hot?cream:olive,hot?brass:ash);
    c.text(box.inner(2),name,hot?cream:tone,1);
}
bool sameSide(Obj* actor,Obj* who){
    if(!actor || !who || !who->IsCritter())return false;
    return actor==who || actor->critter.teamNum==who->critter.teamNum || isMember(who);
}
bool seeActor(Obj* actor){
    if(!shown(actor) || !actor->IsCritter())return false;
    if(isMember(actor))return true;
    if(actor->flags&(fo::ObjectFlag::TransGlass|fo::ObjectFlag::TransEnergy))return false;
    return lineVisible(actor) && intersects(screenBounds(actor),lens.transform.bounds);
}
bool isParticipant(Obj* member){
    return member && shown(member) && member->IsCritter() && !member->critter.IsDead();
}
template<class F>void combatants(F fn){
    if(!inFight() || !world::combat_list || unsigned(world::list_com)>2048)return;
    for(int i=0;i<int(world::list_com);++i){
        auto* who=world::combat_list[i];
        if(isParticipant(who))fn(who,i);
    }
}
bool freeActions(){
    if(!player() || !player()->critter.IsActiveNotDead())return false;
    if(!inventoryCost())return true;
    for(int hand=0;hand<2;++hand){
        auto& slot=world::itemButtonItems[hand];
        if(slot.cantUse)continue;
        auto* it=handItem(player(),hand);
        if(it && game::item_get_type(it)!=weapon){
            if(game::obj_action_can_use(it) && game::item_mp_cost(player(),hand*2,0)==0)return true;
        }else{
            if(it && game::item_w_max_ammo(it)>0){
                if(it->item.charges<game::item_w_max_ammo(it) && game::item_mp_cost(player(),6+hand,0)==0 &&
                    !cartridges(player(),it).empty())return true;
                if(!it->item.charges)continue;
            }
            if(game::item_w_mp_cost(player(),slot.primaryAttack,0)==0)return true;
            if(slot.secondaryAttack!=4 && slot.secondaryAttack!=5 &&
                game::item_w_subtype(it,slot.secondaryAttack) && game::item_w_mp_cost(player(),slot.secondaryAttack,0)==0)
                return true;
        }
    }
    return false;
}
bool letTurnFinish(bool custom){
    if(int(world::combat_free_move)>0)return false;
    if(!custom)return true;
    return option(AutoEnd) && !freeActions();
}
} // namespace refit
