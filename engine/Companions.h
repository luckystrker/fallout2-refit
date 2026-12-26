// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace refit {
Obj* protagonist(){
    return world::partyMemberCount && world::partyMemberList && world::partyMemberList[0].object?
        world::partyMemberList[0].object:player();
}
Obj* memberById(int id){
    for(auto* who:party())if(who->id==id)return who;
    return nullptr;
}
std::vector<Obj*> formation(){
    // Stable party order across turns even though PartyControl swaps obj_dude.
    auto list=party();
    if(list.size()>1 && world::partyMemberList){
        auto find=[&](Obj* o){for(int k=0;k<int(world::partyMemberCount);++k)
            if(world::partyMemberList[k].object==o)return k;return 1000;};
        std::stable_sort(list.begin(),list.end(),[&](auto* a,auto* b){return find(a)<find(b);});
    }
    return list;
}
int bodyArt(Obj* who){
    if(!who || !who->IsCritter())return -1;
    return (1<<24)|(int(who->artFid)&4095);
}
struct GrowthPlan {
    int minLevel=0,every=0;
    std::vector<int> steps;
    bool valid()const{return every>0 && !steps.empty();}
};
struct PartyGrowth {
    bool loaded=false;
    std::map<int,GrowthPlan> source;
    void read(){
        if(loaded)return;
        int pid=0;loaded=true;
        gameLines("data\\party.txt",[&](const char* line){
            Str clean(line);
            if(auto end=clean.find(';');end!=Str::npos)clean.resize(end);
            clean=normalized(clean);
            if(clean.empty())return;
            if(clean[0]=='['){pid=0;return;}
            auto eq=clean.find('=');
            if(eq==Str::npos)return;
            auto attr=clean.substr(0,eq);
            const char* raw=clean.c_str()+eq+1;
            int value=std::atoi(raw);
            if(attr=="PARTY_MEMBER_PID"){pid=value;return;}
            if((pid>>24)!=1)return;
            auto& s=source[pid];
            if(attr=="LEVEL_MINIMUM")s.minLevel=value;
            else if(attr=="LEVEL_UP_EVERY")s.every=value;
            else if(attr=="LEVEL_PIDS"){
                while(*raw && s.steps.size()<32){
                    char* tail=nullptr;
                    long next=std::strtol(raw,&tail,10);
                    if(!tail || tail==raw)break;
                    if((next>>24)==1)s.steps.push_back(next);
                    if(*tail!=',')break;
                    raw=tail+1;
                }
            }
        });
    }
    GrowthPlan plan(Obj* who){
        read();
        if(!who || who==protagonist())return {};
        auto row=source.find(who->protoId);
        return row==source.end()?GrowthPlan{}:row->second;
    }
    int stage(Obj* who)const{
        if(!who || !world::partyMemberLevelUpInfoList || !world::partyMemberPidList)return 0;
        for(int n=1;n<int(world::partyMemberMaxCount);++n)if(world::partyMemberPidList[n]==who->protoId)
            return limit(int(world::partyMemberLevelUpInfoList[n*3]),0,32);
        return 0;
    }
    // Compare growth templates, excluding drugs, equipment and temporary injuries.
    // No calls to the level-up routine and no random roll are made here.
    std::vector<Str> deltas(Obj* who,const GrowthPlan& plan,int target){
        if(!who || target<stage(who) || unsigned(target)>=plan.steps.size())return {};
        fo::Proto *a=nullptr,*b=nullptr;
        int current=stage(who);
        int old=target<=current?int(who->protoId):plan.steps[target-1];
        if(!util::GetProto(old,&a) || !a || !util::GetProto(plan.steps[target],&b) || !b)return {};
        std::vector<Str> values;
        auto change=[&](Str name,int diff){
            if(diff)values.push_back(name+" "+signedNum(diff));
        };
        auto& x=a->critter;auto& y=b->critter;
        using Stats=fo::Proto::Critter::Stats;
        struct Field {const char* title;long Stats::*value;};
        const Field fields[]={
            {tr("ОЗ","HP"),&Stats::health},{tr("ОД","AP"),&Stats::movePoints},{tr("КБ","AC"),&Stats::armorClass},{tr("Сила","Strength"),&Stats::strength},
            {tr("Восприятие","Perception"),&Stats::perception},{tr("Выносл.","Endurance"),&Stats::endurance},{tr("Обаяние","Charisma"),&Stats::charisma},
            {tr("Интеллект","Intelligence"),&Stats::intelligence},{tr("Ловкость","Agility"),&Stats::agility},{tr("Удача","Luck"),&Stats::luck},
            {tr("Урон вблизи","Melee damage"),&Stats::meleeDamage},{tr("Груз","Carry weight"),&Stats::carryWeight},{tr("Инициатива","Sequence"),&Stats::sequence},
            {tr("Лечение","Healing"),&Stats::healingRate},{tr("Крит. удар","Crit. chance"),&Stats::criticalChance},
            {tr("Сопр. ядам","Poison res."),&Stats::poisonResistance},{tr("Рад. защита","Rad. res."),&Stats::radiationResistance}};
        for(auto f:fields)change(f.title,y.base.*f.value+y.bonus.*f.value-x.base.*f.value-x.bonus.*f.value);
        for(int i=0;i<18;++i)if(x.skills[i]!=y.skills[i]){
            auto title=abilityName(i);
            if(!title.empty())change(title,y.skills[i]-x.skills[i]);
        }
        return values;
    }
};
PartyGrowth growth;
enum class Order { Talk, Approach, MoveAside, Stow, Treat, Tactics, Inventory, Study };
constexpr Captions<5> dispositions={{Phrase{"Особое","Custom"},Phrase{"Осторожное","Coward"},Phrase{"Оборона","Defensive"},Phrase{"Нападение","Aggressive"},Phrase{"Ярость","Berserk"}}};
bool mayOrder(Obj* npc){
    return npc && npc!=player() && !inFight() && worldInputAllowed() && isMember(npc) && shown(npc) &&
        npc->critter.IsActiveNotDead() && !game::anim_busy(npc);
}
bool passable(Obj* who,int tile){
    if(!validHex(tile) || game::obj_blocking_at(who,tile,floorNo()))return false;
    bool allowed=true;
    tileObjects(tile,[&](Obj* p){if(exitTile(p))allowed=false;});
    return allowed;
}
int routeLength(Obj* from,int tile,char* out=nullptr){
    if(!from || !validHex(tile) || !validHex(from->tile) || from->tile==tile)return 0;
    return game::make_path_func(from,from->tile,tile,out,1,(void*)fo::funcoffs::obj_blocking_at_);
}
bool walkTo(Obj* who,int tile,bool run=false){
    if(!mayOrder(who) || !passable(who,tile) || !routeLength(who,tile) || game::register_begin(2)<0)return false;
    int r=run?game::register_object_run_to_tile(who,tile,floorNo(),-1,0):
        game::register_object_move_to_tile(who,tile,floorNo(),-1,0);
    if(r<0)return false;
    return game::register_end()==0;
}
int pickPosition(Obj* who,int center,int distance,const std::unordered_set<int>& claimed,int avoid=-1){
    if(!mayOrder(who) || !validHex(center))return -1;
    std::vector<std::pair<int,int>> candidates;
    around(center,distance+1,[&](int t){
        if(t==who->tile || t==avoid || claimed.count(t))return;
        int gap=game::tile_dist(t,center);
        if(gap<distance || gap>distance+1 || !passable(who,t))return;
        int delta=game::tile_dist(who->tile,t);
        candidates.emplace_back((gap-distance)*5+delta,t);
    });
    std::sort(candidates.begin(),candidates.end());
    for(int i=0;i<std::min(12,int(candidates.size()));++i){
        int t=candidates[i].second;
        if(routeLength(who,t)>0)return t;
    }
    return -1;
}
bool reposition(Obj* who,bool away,std::unordered_set<int>& claimed){
    if(!mayOrder(who))return false;
    int gap=game::obj_dist(player(),who);
    if(gap<0 || (away?gap>=4:gap<=1))return false;
    int tile=pickPosition(who,player()->tile,away?4:1,claimed);
    if(tile<0 || !walkTo(who,tile,gap>=5))return false;
    claimed.insert(tile);
    return true;
}
bool stow(Obj* npc){
    if(!mayOrder(npc))return false;
    bool done=false;
    for(int side=0;side<2;++side){
        auto* item=handItem(npc,side);
        if(item && game::item_get_type(item)==weapon && !game::inven_unwield(npc,side))done=true;
    }
    return done;
}
bool treat(Obj* npc){
    if(!mayOrder(npc) || npc->critter.health>=stat(npc,7))return false;
    // An order authorizes one ordinary Stimpak from the recipient's bag.
    // Never spend a Super Stimpak, antidote or the player's last medicine.
    for(int i=0;i<npc->invenSize;++i){
        auto* it=npc->invenTable[i].object;
        if(it && int(it->protoId)==40 && game::item_get_type(it)==drug)return game::obj_use_item_on(npc,npc,it)>=0;
    }
    return false;
}
int partyCommand(Command cmd){
    if(inFight() || !canAct() || cmd<Gather || cmd>HealTeam)return 0;
    int n=0;
    std::unordered_set<int> claimed;
    for(auto* who:formation()){
        if(!mayOrder(who))continue;
        bool ok=false;
        if(cmd==Holster)ok=stow(who);
        if(cmd==HealTeam)ok=treat(who);
        if(cmd==Gather || cmd==Spread)ok=reposition(who,cmd==Spread,claimed);
        if(ok)++n;
    }
    logbook.add(Str(commands[cmd].label())+"   /   "+(n?tr("Выполняют   ","Responding   ")+num(n):tr("Нет доступных действий","No actions available")),n?soft:amber);
    return n;
}
} // namespace refit
