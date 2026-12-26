// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace preview {
int disposition=2,orderTile=-1;
std::map<int,Obj*> obstacles;
namespace func {
long partyMemberHasAIDisposition(Obj*,long i){return i>=0 && i<4;}
long ai_get_disposition(Obj*){return disposition;}
long ai_set_disposition(Obj*,long i){disposition=i;return 0;}
long action_talk_to(Obj*,Obj*){return 0;}
Obj* obj_blocking_at(Obj* ignore,long t,long){
    auto n=obstacles.find(t);
    return n==obstacles.end() || ignore==n->second?nullptr:n->second;
}
long make_path_func(Obj*,long from,long to,char* out,long,void* ignore){
    if(!out)return tile_dist(from,to);
    std::vector<int> previous(40000,-1),dirs(40000);
    std::deque<int> queue{int(from)};
    previous[from]=from;
    while(!queue.empty()){
        int at=queue.front();queue.pop_front();
        if(at==to)break;
        for(int j=0;j<6;++j){
            int t=tile_num_in_direction(at,j,1);
            if(t<0 || t>=40000 || previous[t]>=0 || (!ignore && obstacles.count(t)))continue;
            previous[t]=at;dirs[t]=j;queue.push_back(t);
        }
    }
    if(previous[to]==-1)return 0;
    int steps=0;for(int n=to;n!=from;n=previous[n])out[steps++]=char(dirs[n]);
    std::reverse(out,out+steps);return steps;
}
long register_begin(long){return 0;}
long register_end(){return 0;}
long register_object_move_to_tile(Obj*,long tile,long,long,long){orderTile=tile;return 0;}
long register_object_run_to_tile(Obj*,long tile,long,long,long){orderTile=tile;return 0;}
}
}
namespace fo::funcoffs {const DWORD obj_blocking_at_=0;}
