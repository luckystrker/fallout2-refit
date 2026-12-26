// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace preview {
int rawStat[35]={};
int statMods[35]={},portraitXP=0;
long ranks[fo::PERK_count]={};
long skillValue[18]={};
namespace func {
long stat_get_base_direct(Obj*,long n){return rawStat[n];}
long stat_get_base(Obj*,long n){return rawStat[n]+(n<=6?1:0);}
long stat_get_bonus(Obj*,long n){return statMods[n];}
long stat_pc_min_exp(){return 3000;}
long skill_points(Obj*,long n){return n==0?9:0;}
long trait_adjust_skill(long){return -10;}
long skill_is_tagged(long n){return n==0 || n==6 || n==14;}
long perk_adjust_skill(Obj*,long){return 0;}
long skill_game_difficulty(long){return 0;}
long skillLevelCost(long value){return value>100?2:1;}
const char* perk_name(long i){return var::perk_data[i].name;}
const char* perk_description(long i){return var::perk_data[i].description;}
long perk_skilldex_fid(long n){return var::perk_data[n].image;}
long critter_kill_count(long i){return i==3?1:i==12?9:i==7?12:0;}
const char* critter_kill_name(long i){return i==3?"Супермутанты":i==12?"Богомолы":"Крысы";}
const char* critter_kill_info(long){return "Число побеждённых противников этого типа.";}
}
}
namespace sfall {
int RefitXP(int,int fallback){return preview::portraitXP?preview::portraitXP:fallback;}
const fo::PerkInfo* customAward=nullptr;
const void* RefitPerkInfo(int id){return id==0?customAward:nullptr;}
void RefitAwards(void* object,AwardVisitor visit){
    if(preview::englishPass)visit(object,false,1,6,"Special training","Training from a quest.");
    else visit(object,false,1,6,"Особый навык","Дополнительная способность из сценария.");
}
}
