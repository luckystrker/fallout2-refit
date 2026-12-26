// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace preview {
int burstMode=45,radius=0;
namespace func {
long critter_compute_ap_from_distance(Obj* actor,long n){
    int flags=actor->critter.damageFlags&12;
    return n*(flags==12?8:flags?4:1);
}
long item_w_anim_weap(Obj*,fo::AttackType){return burstMode;}
long item_w_range(Obj*,long){return 24;}
long item_w_area_damage_radius(Obj*,long){return radius;}
long tile_num_in_direction(long from,long dir,long span){
    static const int delta[2][6]={{-1,199,200,201,1,-200},{-201,-1,200,1,-199,-200}};
    if(unsigned(dir)>=6)return -1;
    for(int j=0;j<span;++j)from+=delta[from&1][dir];
    return from;
}
}
}
