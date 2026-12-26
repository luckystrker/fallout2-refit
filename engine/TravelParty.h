// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace refit {
// A second route query is a probe only. It never changes collision flags or
// permits anyone to move through a solid actor.
bool canStepAside(Obj* o){
    return o && o!=player() && o->IsCritter() && isMember(o) && shown(o) && o->critter.IsActiveNotDead() &&
        game::ai_get_distance_pref_value(o)!=4 && !game::anim_busy(o);
}
Obj* __stdcall softBlock(Obj* mover,int tile,int floor){
    auto* obstacle=game::obj_blocking_at(mover,tile,floor);
    return canStepAside(obstacle)?nullptr:obstacle;
}
#ifndef REFIT_PREVIEW
static __declspec(naked) void partyProbe(){
    __asm {
        pushad
        push ebx
        push edx
        push eax
        call softBlock
        mov [esp+28],eax
        popad
        retn
    }
}
#endif
struct PartyTravel {
    int origin=-1,destination=-1,elevation=-1,place=-1,after=-1,steps=0;
    bool running=false,waiting=false;
    DWORD intent=0,asked=0,check=0;
    void abort(){origin=destination=-1;waiting=false;steps=0;}
    void reset(){*this=PartyTravel{};}
    void note(int tile){
        abort();
        if(!option(ClearPath) || !validHex(tile) || !worldInputAllowed() || inFight() || !canAct() ||
            game::tile_dist(player()->tile,tile)>40 || !lens.live)return;
        auto* blocker=game::obj_blocking_at(player(),tile,floorNo());
        if(blocker && !canStepAside(blocker))return;
        origin=player()->tile;destination=tile;place=mapNo();elevation=floorNo();
        running=bool(option(Running))!=shift();intent=nowMs();
    }
    bool valid()const{
        return !inFight() && worldInputAllowed() && origin>=0 && player()->tile==origin &&
            mapNo()==place && floorNo()==elevation && nowMs()-intent<3600 && option(ClearPath);
    }
    bool tryClear(){
        if(!valid() || !canAct() || steps>=3)return false;
        std::array<char,1000> path{};
        int n=game::make_path_func(player(),origin,destination,path.data(),1,
#ifndef REFIT_PREVIEW
            reinterpret_cast<void*>(partyProbe)
#else
            reinterpret_cast<void*>(softBlock)
#endif
        );
        if(n<=0 || n>160)return false;
        int t=origin;
        std::unordered_set<int> reserved{t};
        Obj* who=nullptr;
        for(int i=0;i<n;++i){
            if(unsigned(path[i])>=6)return false;
            t=game::tile_num_in_direction(t,path[i],1);
            if(!validHex(t))return false;
            reserved.insert(t);
            auto* o=game::obj_blocking_at(player(),t,elevation);
            if(!who && canStepAside(o))who=o;
        }
        if(!who || !mayOrder(who) || game::obj_dist(player(),who)>12 || t!=destination)return false;
        int target=pickPosition(who,who->tile,1,reserved,player()->tile);
        if(target<0 || !walkTo(who,target))return false;
        asked=nowMs();waiting=true;++steps;return true;
    }
    void follow(DWORD now,DWORD inhibit){
        if(after<0){after=player()->tile;return;}
        if(!option(KeepClose) || waiting || int(now-inhibit)<0 || after==player()->tile || now-check<600)return;
        check=now;after=player()->tile;
        std::unordered_set<int> claimed;
        for(auto* npc:formation()){
            if(!mayOrder(npc) || !canStepAside(npc))continue;
            int gap=game::obj_dist(player(),npc);
            if(gap<9 || gap>35)continue;
            int dest=pickPosition(npc,player()->tile,3,claimed);
            if(validHex(dest) && walkTo(npc,dest,true))claimed.insert(dest);
        }
    }
    void tick(DWORD pause){
        if(inFight() || !worldInputAllowed() || !lens.live){reset();return;}
        if(!valid()){abort();follow(nowMs(),pause);return;}
        // Give Fallout its normal walking attempt first. Do not override
        // walkable detours, an alternate user click or an ongoing animation.
        if(!waiting && nowMs()-intent<100)return;
        if(waiting && nowMs()-asked<410)return;
        if(!canAct()){if(!waiting)abort();return;}
        if(routeLength(player(),destination)>0 && !game::obj_blocking_at(player(),destination,elevation)){
            if(waiting && game::register_begin(2)>=0){
                int r=running?game::register_object_run_to_tile(player(),destination,elevation,-1,0):
                    game::register_object_move_to_tile(player(),destination,elevation,-1,0);
                if(r>=0)game::register_end();
            }
            abort();return;
        }
        if(!tryClear() && (!waiting || nowMs()-asked>1700))abort();
    }
};
PartyTravel trail;
} // namespace refit
