// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace preview {
std::map<std::pair<int,int>,Str> messages;
std::map<int,int> failures;
int restCode=0,movieCode=0;
void loadMsg(int file,Str filename) {
    std::ifstream input(path+"\\data\\text\\English\\game\\"+filename+".msg");
    Str line;
    while(std::getline(input,line)) {
        int n=0;
        if(sscanf_s(line.c_str()," {%d}",&n)!=1)continue;
        auto pos=line.find("}{",line.find("}{")+2);
        if (pos==Str::npos)continue;
        auto end=line.find('}',pos+2);
        messages[{file,n}]=line.substr(pos+2,end-pos-2);
    }
}
namespace func {
void game_time_date(long* m,long* d,long* y){*m=8;*d=3+var::fallout_game_time/864000;*y=2241;}
long game_time_hour(){int mins=(var::fallout_game_time/600)%1440;return mins/60*100+mins%60;}
long wmMatchAreaFromMap(long,long* p){*p=var::WorldMapCurrArea;return *p>=0?0:-1;}
long automapDisplayMap(long){return 1;}
const char* map_get_short_name(long){return "Карта";}
long critter_can_obj_dude_rest(){return 1;}
long partyMemberMaxHealingNeeded(){return 10;}
void PipAlarm(long e){restCode=e;}
void PipArchives(long e){movieCode=e;}
long gmovie_has_been_played(long e){return e==2 || e==3;}
}
}
namespace sfall {
bool RefitQuestFailed(long n,long v){return preview::failures.count(n) && v>=preview::failures[n];}
}
