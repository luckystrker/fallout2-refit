// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace refit {
bool worldInputAllowed();
// The HUD indexes hands in the order used by itemButtonItems, left=0,
// right=1. Inventory gear uses torso=0, right=1, left=2.
int activeHand(){return game::intface_is_item_right_hand()?1:0;}
Obj* handItem(Obj* owner,int hand){return gear(owner,hand?1:2);}
int inventoryCost(){return inFight()?std::max(0,int(sfall::Inventory::GetInvenApCost())):0;}
int ap(){return player()?int(player()->critter.movePoints):0;}
bool affordable(int cost){return cost>=0 && (!inFight() || ap()>=cost);}
bool canAct(){
    return worldInputAllowed() && player()->critter.IsActiveNotDead() && !game::anim_busy(player()) &&
        game::intface_is_enabled();
}
void pay(int cost){
    if(inFight() && cost>0 && player()){
        auto& points=player()->critter.movePoints;points=std::max(0L,points-cost);
        game::intface_update_move_points(points,world::combat_free_move);
    }
}
void refreshHands(){game::intface_update_items(0,-1,-1);}
bool activateHand(int hand){
    if(hand<0 || hand>1 || !canAct())return false;
    if(hand!=activeHand())game::intface_toggle_items(1);
    return hand==activeHand();
}
int heldIn(Obj* who,Obj* thing){
    if(thing && handItem(who,1)==thing)return 1;
    if(thing && handItem(who,0)==thing)return 0;
    return -1;
}
struct AttackChoice {int mode=0,hit=0,cost=0;Str name;};
Str fist(int mode){
    const char* names[]={tr("Кулак","Punch"),tr("Нога","Kick"),tr("Кулак","Punch"),tr("Нога","Kick"),tr("Кулак","Punch"),tr("Нога","Kick"),"","",tr("Сильный","Strong"),tr("Молот","Hammer"),
        tr("С размаха","Haymaker"),tr("Джеб","Jab"),tr("Ладонь","Palm"),tr("Пробой","Piercing"),tr("Сильный","Strong"),tr("Резкий","Snap"),tr("Силовой","Power"),tr("Бедро","Hip"),tr("Крюк","Hook"),tr("Пробой","Piercing")};
    return names[limit(mode,0,19)];
}
struct Arm {
    int side=0,mode=0,cap=0,loaded=0,pid=0,reserve=0,fid=0;
    bool active=false,blocked=false,isWeapon=false;
    Obj* it=nullptr;
    Str name,round;
    std::vector<AttackChoice> modes;
    AttackChoice current()const{
        for(auto& a:modes)if(a.mode==mode)return a;
        return modes.empty()?AttackChoice{}:modes.front();
    }
    void read(int which){
        *this=Arm{};side=which;active=which==activeHand();
        auto& item=world::itemButtonItems[which];
        Obj* actor=player();it=handItem(actor,which);mode=item.mode;
        blocked=item.cantUse!=0;
        fo::Proto* def=nullptr;
        if(it && (!util::GetProto(it->protoId,&def) || !def)){blocked=true;return;}
        isWeapon=!it || def->item.type==weapon;
        fid=it?def->item.inventoryFid:int(item.fid);
        name=it?nameOf(it):tr("Без оружия","Unarmed");
        if(it && isWeapon){
            cap=limit(game::item_w_max_ammo(it),0,100000);
            if(cap){
                loaded=limit(it->item.charges,0,cap);
                pid=loaded?int(it->item.ammoPid):rememberedAmmo(it);
                if(pid<=0)pid=int(it->item.ammoPid);
                if(pid<=0)pid=def->item.weapon.ammoPid;
                round=protoName(pid);
                reserve=roundsOf(actor,pid);
            }
        }
        if(!active)return;
        if(!isWeapon){
            modes.push_back({0,int(item.primaryAttack),int(game::item_mp_cost(actor,which*2,0)),tr("Применить","Use")});
            return;
        }
        for(int j=0;j<2;++j){
            int hit=j?item.secondaryAttack:item.primaryAttack;
            if(hit<0 || hit>19)continue;
            if(j && (hit==4 || hit==5 || !game::item_w_subtype(it,hit)))continue;
            int base=1+2*j;
            Str label=it?attackLabel(def->item.flagsExt,j):fist(hit);
            if(label.empty())label=tr("Атака","Attack");
            modes.push_back({base,hit,int(game::item_w_mp_cost(actor,hit,0)),label});
            if(game::item_w_called_shot(actor,hit)&1)
                modes.push_back({base+1,hit,int(game::item_w_mp_cost(actor,hit,1)),label+tr(" / цель"," / aimed")});
        }
        if(cap>0 && loaded<cap)modes.push_back({5,6+which,int(game::item_mp_cost(actor,6+which,0)),tr("Перезарядка","Reload")});
    }
    bool select(int action)const{
        if(!active || blocked || !canAct() || it!=handItem(player(),side) || side!=activeHand())return false;
        if(std::none_of(modes.begin(),modes.end(),[&](auto& a){return a.mode==action;}))return false;
        for(int n=0;n<6 && world::itemButtonItems[side].mode!=action;++n)
            game::intface_toggle_item_state();
        return world::itemButtonItems[side].mode==action;
    }
};
struct Rounds {
    int id=0,amount=0,fid=0;
    Str name,details;
    bool matches=false;
};
std::vector<Rounds> cartridges(Obj* who,Obj* gun){
    std::vector<Rounds> results;
    if(!who || !gun || game::item_get_type(gun)!=weapon)return results;
    fo::Proto* wp=nullptr;
    if(!util::GetProto(gun->protoId,&wp) || !wp || !wp->item.weapon.maxAmmo || gun->protoId==390)return results;
    for(int i=0;i<who->invenSize;++i){
        auto* p=who->invenTable[i].object;
        fo::Proto* desc=nullptr;
        if(!p || !util::GetProto(p->protoId,&desc) || !desc || desc->item.type!=ammo)continue;
        auto& a=desc->item.ammo;
        if(a.caliber!=wp->item.weapon.caliber ||
            std::any_of(results.begin(),results.end(),[&](auto& e){return e.id==p->protoId;}))continue;
        auto qty=roundsOf(who,p->protoId);if(!qty)continue;
        Str detail=tr("Урон ","Damage ")+num(a.damageMult)+"/"+num(std::max(1L,a.damageDiv))+
            tr("   КБ ","   AC ")+signedNum(a.acAdjust)+tr("   СУ ","   DR ")+signedNum(a.drAdjust);
        results.push_back({int(p->protoId),qty,int(desc->item.inventoryFid),nameOf(p),detail,(game::item_w_can_reload(gun,p)&1)!=0});
    }
    return results;
}
int ammoChoice(Obj* gun,const std::vector<Rounds>& choices){
    int wanted=rememberedAmmo(gun),count=0,matching=0;
    for(auto& c:choices)if(c.matches && c.amount>0){
        if(c.id==wanted)return wanted;
        ++count;matching=c.id;
    }
    return count<2?matching:-1;
}
bool loadGun(Obj* who,int side,int ammoId,bool afterCombat){
    auto* gun=handItem(who,side);
    if(!gun || game::item_get_type(gun)!=weapon || ammoId<=0 || !who->critter.IsActiveNotDead())return false;
    int cap=game::item_w_max_ammo(gun);
    if(cap<=0 || gun->item.charges>=cap)return false;
    int cost=0;
    if(afterCombat){if(inFight())return false;}
    else{
        if(who!=player() || !canAct())return false;
        cost=inFight()?game::item_mp_cost(who,6+side,0):0;
        if(!affordable(cost)){logbook.add(tr("Не хватает ОД для перезарядки","Not enough AP to reload"),amber);return false;}
    }
    auto available=cartridges(who,gun);
    if(std::none_of(available.begin(),available.end(),[&](auto& c){return c.id==ammoId && c.matches;}))return false;
    int had=gun->item.charges;
    for(int pass=0;pass<200 && gun->item.charges<cap;++pass){
        Obj* ammoPack=nullptr;
        for(int i=0;i<who->invenSize;++i){
            auto* p=who->invenTable[i].object;
            if(p && p->protoId==ammoId && p->item.charges>0){ammoPack=p;break;}
        }
        if(!ammoPack || !reload(who,gun,ammoPack))break;
    }
    if(gun->item.charges<=had)return false;
    pay(cost);
    if(who==player()){
        refreshHands();
        if(side==activeHand() && world::itemButtonItems[side].mode==5)game::intface_toggle_item_state();
    }
    return true;
}
// Only an explicit selection may replace an existing cartridge type.
// Stock unloading creates physical ammo packs. Return every one of them
// to the same character, then charge the reload once via the shared path.
bool explicitLoad(int side,int pid){
    auto* who=player();
    if(!canAct() || unsigned(side)>1 || !affordable(inFight()?game::item_mp_cost(who,6+side,0):0))return false;
    auto* gun=handItem(who,side);
    auto list=cartridges(who,gun);
    auto row=std::find_if(list.begin(),list.end(),[&](auto& r){return r.id==pid;});
    if(row==list.end() || row->amount<1)return false;
    if(row->matches)return loadGun(who,side,pid,false);
    if(!gun || gun->item.ammoPid==pid || !game::item_w_can_unload(gun))return false;
    int previous=gun->item.ammoPid;
    for(int i=0;i<200 && gun->item.charges;++i){
        int before=gun->item.charges;
        auto* pack=game::item_w_unload(gun);
        if(!pack)break;
        fo::BoundRect region{};
        game::obj_disconnect(pack,&region);
        if(game::item_add_force(who,pack,1)<0){
            int left=game::item_w_reload(gun,pack);
            if(left==0)game::obj_destroy(pack);
            else game::item_add_force(who,pack,1);
            break;
        }
        if(before<=gun->item.charges)break;
    }
    if(gun->item.charges==0 && loadGun(who,side,pid,false))return true;
    logbook.add(protoName(previous)+tr("   /   Не удалось сменить патроны","   /   Could not switch ammo"),amber);
    refreshHands();
    return false;
}
int refillTeam(){
    int loaded=0;
    if(inFight() || !option(AutoReload))return 0;
    for(auto* who:party()){
        for(int side=0;side<=1;++side){
            auto* gun=handItem(who,side);
            if(!gun || game::item_get_type(gun)!=weapon || gun->item.charges>=game::item_w_max_ammo(gun))continue;
            auto available=cartridges(who,gun);
            int choice=ammoChoice(gun,available);
            if(choice<0)logbook.add(nameOf(who)+"   /   "+nameOf(gun)+tr("   Несколько типов патронов","   Multiple ammo types"),amber);
            else if(choice>0 && loadGun(who,side,choice,true))++loaded;
        }
    }
    return loaded;
}
int quickCost(const HotItem& item){
    if(!inFight() || !item.pid || !item.item)return 0;
    if(item.kind==ammo)return game::item_mp_cost(player(),6+activeHand(),0);
    int hand=heldIn(player(),item.item);
    if(hand<0)return inventoryCost();
    return item.kind==weapon?0:game::item_mp_cost(player(),hand*2,0);
}
// Show why a quick use failed instead of leaving an apparently live button
// silent. Never replay a consumable after an animation or a change of turn.
bool quickReady(){
    if(canAct())return true;
    if(worldInputAllowed())logbook.add(tr("Персонаж занят. Повторите действие позже.","Character busy. Try again in a moment."),amber);
    return false;
}
enum class Reach { Ready, Distant, Blocked };
Reach medicineReach(Obj* who){
    if(!who || !shown(who) || who->critter.IsDead())return Reach::Blocked;
    if(who==player())return Reach::Ready;
    if(!player() || game::obj_dist(player(),who)>1)return Reach::Distant;
    return lineVisible(who)?Reach::Ready:Reach::Blocked;
}
Str reachNotice(Reach state){
    return state==Reach::Distant?tr("Для применения подойдите ближе","Move closer to use"):
        tr("Цель недоступна","Target unavailable");
}
bool useQuick(int n,bool offhand=false,Obj* target=nullptr){
    if(!quickReady())return false;
    Obj* actor=player();
    auto h=shortcut(actor,n);
    if(!h.pid || !h.item || !h.count || !contains(actor,h.item)){
        if(h.pid)logbook.add(h.title+tr("   /   Нет в запасе","   /   Out of stock"),amber);
        return false;
    }
    if(target && h.kind!=drug)return false;
    auto unavailable=[&](){
        logbook.add(h.title+tr("   /   Нельзя применить","   /   Cannot use"),amber);
        return false;
    };
    int cost=quickCost(h);
    if(!affordable(cost)){logbook.add(tr("Не хватает ОД   /   ","Not enough AP   /   ")+h.title,amber);return false;}
    if(h.kind==weapon || h.kind==armor){
        int which=heldIn(actor,h.item);
        if(which>=0)return activateHand(which);
        if(h.kind==armor && gear(actor,0)==h.item)return false;
        int right=offhand?!activeHand():activeHand();
        if(!wieldSingle(actor,h.item,right!=0))return unavailable();
    }else if(h.kind==ammo){
        return explicitLoad(activeHand(),h.pid);
    }else if(h.kind==drug){
        Obj* recipient=target?target:actor;
        auto reach=isMember(recipient)?medicineReach(recipient):Reach::Blocked;
        if(reach!=Reach::Ready){
            logbook.add(reachNotice(reach),amber);return false;
        }
        if(game::obj_use_item_on(actor,recipient,h.item)<0)return unavailable();
    }else{
        if(!game::obj_action_can_use(h.item) || game::obj_use_item(actor,h.item)<0)return unavailable();
    }
    pay(cost);refreshHands();game::intface_update_hit_points(0);
    return true;
}
} // namespace refit
