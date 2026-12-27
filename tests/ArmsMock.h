// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace preview {
bool noCost=false;
bool denyUse=false;
void (*onHandUse)()=nullptr;
namespace func {
long intface_is_enabled(){return 1;}
long intface_is_hidden(){return 0;}
void intface_update_items(long,long,long){}
void intface_update_move_points(long,long){}
void intface_update_hit_points(long){}
void intface_use_item(){if(onHandUse)onHandUse();}
long intface_toggle_items(long){whichHand=!whichHand;return 0;}
void intface_toggle_item_state(){auto& state=var::itemButtonItems[whichHand];state.mode=state.mode%5+1;}
long item_mp_cost(Obj*,long mode,long aim){return mode==6 || mode==7?2:5+aim;}
long item_w_called_shot(Obj*,long mode){return mode!=3;}
long item_w_mp_cost(Obj*,long mode,long aim){return noCost?0:item_mp_cost(nullptr,mode,aim);}
long item_w_subtype(Obj* it,long mode){
    if(!it)return 1;
    return ((proto[it->protoId].item.flagsExt>>(4*(mode%2)))&15)!=0?4:0;
}
long obj_dist(Obj* a,Obj* b){return tile_dist(a->tile,b->tile);}
long obj_use_item_on(Obj* from,Obj* target,Obj* it){
    if(denyUse || item_remove_mult(from,it,1))return -1;
    target->critter.health+=4;return 0;
}
long obj_use_item(Obj* who,Obj* it){return obj_use_item_on(who,who,it);}
}
}
namespace sfall { long Inventory::GetInvenApCost(){return 3;} }
