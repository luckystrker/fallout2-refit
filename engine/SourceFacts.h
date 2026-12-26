// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace refit {
// The engine exposes totals by source family. Split a total only when
// the individual rules reproduce that exact total on this installation.
struct SourceFacts {
    using Card=CharacterCard;
    std::vector<std::pair<Str,int>> parts;
    void add(Str name,int value){
        if(value && !name.empty())parts.emplace_back(std::move(name),value);
    }
    void apply(Card& card,int actual,const Str& fallback){
        int combined=0;
        for(auto& p:parts)combined+=p.second;
        if(combined!=actual){card.change(fallback,actual);return;}
        for(auto& p:parts)card.change(p.first,p.second);
    }
    static int traitStat(int trait,int n,Obj* owner){
        switch(trait){
        case fo::TRAIT_gifted:return n<7;
        case fo::TRAIT_bruiser:return n==0?2:n==8?-2:0;
        case fo::TRAIT_small_frame:return n==5?1:n==12?-10*game::stat_get_base_direct(owner,0):0;
        case fo::TRAIT_kamikaze:return n==9?-game::stat_get_base_direct(owner,n):n==13?5:0;
        case fo::TRAIT_heavy_handed:return n==11?4:n==16?-30:0;
        case fo::TRAIT_finesse:return n==15?10:0;
        case fo::TRAIT_fast_metabolism:return n==14?2:(n==31 || n==32)?-game::stat_get_base_direct(owner,n):0;
        default:return 0;
        }
    }
    static int traitSkill(int trait,int n){
        if(trait==fo::TRAIT_gifted)return -10;
        if(trait!=fo::TRAIT_good_natured)return 0;
        if(n<6)return -10;
        if(n==6 || n==7 || n==14 || n==15)return 15;
        return 0;
    }
    static void traits(Card& card,Obj* who,int id,int actual,bool skill){
        SourceFacts facts;
        for(int k=0;k<2;++k){
            int n=world::pc_trait[k];
            if(n<0 || n>=fo::TRAIT_count)continue;
            facts.add(label(world::trait_data[n].name),skill?traitSkill(n,id):traitStat(n,id,who));
        }
        facts.apply(card,actual,tr("Особенности","Traits"));
    }
    static void perks(Card& card,int n,int actual,const int* ranks){
        if(!actual)return;
        SourceFacts facts;
        auto rank=[&](int id,int value){
            if(ranks[id]>0)facts.add(label(game::perk_name(id)),value);
        };
        if(n==6 || n==7){
            rank(fo::PERK_medic,10);rank(fo::PERK_vault_city_training_perk,5);
            if(n==7)rank(fo::PERK_living_anatomy_perk,10);
        }
        if(n>=8 && n<=11)rank(fo::PERK_thief_perk,10);
        if(n==8 && actual>=20)rank(fo::PERK_ghost,20);
        if(n==9 || n==10)rank(fo::PERK_master_thief,15);
        if(n==10)rank(fo::PERK_harmless_perk,20);
        if(n==12 || n==13)rank(fo::PERK_mr_fixit,10);
        if(n==14){rank(fo::PERK_speaker,20);rank(fo::PERK_expert_excrement_expediter_perk,5);}
        if(n==14 || n==15)rank(fo::PERK_negotiator_perk,10);
        if(n==15)rank(fo::PERK_salesman_perk,20);
        if(n==16)rank(fo::PERK_gambler_perk,20);
        if(n==17){rank(fo::PERK_survivalist,25);rank(fo::PERK_ranger,15);}
        facts.apply(card,actual,tr("Способности","Perks"));
    }
};
} // namespace refit
