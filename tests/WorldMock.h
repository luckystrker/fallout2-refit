// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace preview {
bool awareness=false;
double routeTime=1.0;
long seen[16]{};
int trips=0,lastX=-1,lastY=-1,pathfinder=0;
namespace func {
long wmFindCurSubTileFromPos(long x,long y,long** cell) {
    if(x<0 || y<0 || x>=1400 || y>=1500)throw std::runtime_error("Outside world");
    static long data[7];
    data[0]=x/50==6;
    int d=std::max(std::abs(x-390)/95,std::abs(y-170)/72);
    data[6]=d<3?2:(d==3?1:0);*cell=data;
    return 0;
}
long wmAreaIsKnown(long i){return seen[i]>0;}
long wmAreaVisitedState(long i){return seen[i];}
long wmWorldPosInvalid(long x,long y){return x==0;}
void wmPartyInitWalking(long x,long y){
    ++trips;lastX=x;lastY=y;var::In_WorldMap=1;var::WorldMapCurrArea=DWORD(-1);
}
long wmInterfaceCenterOnParty(){var::wmWorldOffsetX=205;var::wmWorldOffsetY=0;return 0;}
long wmCarGasAmount(){return 32000;}
long perk_level(Obj*,long n) {return ranks[n]?ranks[n]:n==43?pathfinder:n==0 && awareness;}
void mouse_set_position(long x,long y){mx=x;my=y;}
}
}
namespace sfall {
double RefitTravelTime(){return preview::routeTime;}
}
