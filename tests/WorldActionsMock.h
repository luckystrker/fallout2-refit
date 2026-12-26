// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace preview {
bool shut=false,jammed=false,camp=false;
Obj* picked=nullptr,*usedKey=nullptr;
int selectedSkill=-1,actionResult=0;
fo::ScriptInstance* doorScript=nullptr;
namespace func {
long scr_ptr(long sid,fo::ScriptInstance** script){
    if(!doorScript || doorScript->id!=sid)return -1;
    *script=doorScript;
    return 0;
}
long obj_is_locked(Obj*){return shut;}
long obj_is_open(Obj*){return 0;}
long obj_lock_is_jammed(Obj*){return jammed;}
long obj_portal_is_walk_thru(Obj*){return 0;}
long obj_action_can_talk_to(Obj*){return 1;}
long action_get_an_object(Obj*,Obj* target){picked=target;return 0;}
long action_loot_container(Obj*,Obj*){return 0;}
long action_use_an_object(Obj*,Obj*){return 0;}
long action_use_skill_on(Obj*,Obj*,long i){selectedSkill=i;return 0;}
long action_use_an_item_on_object(Obj*,Obj*,Obj* key){usedKey=key;return actionResult;}
long obj_examine(Obj*,Obj*){return 0;}
long obj_look_at(Obj*,Obj*){return 0;}
void use_inventory_on(Obj*){}
long ai_get_distance_pref_value(Obj*){return camp?4:tactics[3];}
}
}
namespace preview::func {
const char* combat_get_loc_name(Obj*,long n){
    static const char* body[]={"Голова","Левая рука","Правая рука","Туловище","Правая нога","Левая нога","Глаза","Пах"};
    return unsigned(n)<8?body[n]:"";
}
}
