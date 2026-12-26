// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace refit {
enum class Kind { Loose, Body, Cache, Door, Passage, Machine, Person, Unknown };
Kind fieldKind(Obj* obj){
    if(!obj || obj==player() || obj->owner || !shown(obj))return Kind::Unknown;
    // Most fixed containers in Klamath disable the engine's own outline.
    // Expose only discovered containers to our scanner. Visibility through
    // roofs and walls is still checked by inspectable() before any hit.
    if((obj->flags&fo::ObjectFlag::NoHighlight) &&
       (!(obj->flags&fo::ObjectFlag::Seen) || !obj->IsItem() ||
        (obj->flags&(fo::ObjectFlag::TransGlass|fo::ObjectFlag::TransEnergy)) ||
        game::item_get_type(obj)!=container))return Kind::Unknown;
    if(obj->IsItem()){
        if(game::item_get_type(obj)==container)return Kind::Cache;
        if(obj->flags&fo::ObjectFlag::NoRemove)return Kind::Unknown;
        return Kind::Loose;
    }
    if(obj->IsCritter())return obj->critter.IsDead()?Kind::Body:Kind::Person;
    if(exitTile(obj))return Kind::Door;
    auto type=sceneryKind(obj);
    if(type==0)return Kind::Door;
    if(type>=1 && type<=4)return Kind::Passage;
    if(type==5 && game::obj_action_can_use(obj))return Kind::Machine;
    return Kind::Unknown;
}
bool inspectable(Obj* obj){
    if(fieldKind(obj)==Kind::Unknown)return false;
    if(obj->IsCritter() && (obj->flags&(fo::ObjectFlag::TransGlass|fo::ObjectFlag::TransEnergy)))return false;
    if(exitTile(obj) && !(obj->flags&fo::ObjectFlag::Seen))return false;
    // Being on the same map does not make a container or a secret device
    // visible. Test both the map view and the engine line of sight.
    return lineVisible(obj) && intersects(screenBounds(obj),lens.transform.bounds);
}
struct ObjectRef {
    int id=-1,tile=-1,level=-1,map=-1,pid=-1;
    ObjectRef()=default;
    ObjectRef(Obj* source){
        if(!source)return;
        id=source->id;tile=source->tile;level=source->elevation;map=mapNo();pid=int(source->protoId);
    }
    Obj* find(bool visible=true)const{
        if(!validHex(tile) || map!=mapNo() || level!=floorNo())return nullptr;
        Obj* found=nullptr;
        tileObjects(tile,[&](Obj* o){
            if(o->id==id && int(o->protoId)==pid && !o->owner && (!visible || inspectable(o)))found=o;
        });
        return found;
    }
};
int openedIndex(Obj* obj){
    return int((unsigned(obj->id)*781u+unsigned(obj->tile)*17u+unsigned(mapNo())*179u+floorNo())&0xfffff);
}
void noteSearched(Obj* obj){
    if(!obj || !validHex(obj->tile) || (fieldKind(obj)!=Kind::Cache && fieldKind(obj)!=Kind::Body))return;
    auto key=openedIndex(obj);
    setPref('o',key,obj->id);setPref('O',key,obj->protoId);
}
bool wasSearched(Obj* obj){
    if(!obj)return false;
    auto key=openedIndex(obj);
    return pref('o',key)==obj->id && pref('O',key)==obj->protoId;
}
int groundAmount(Obj* item){
    if(!item || !item->IsItem())return 1;
    return int(item->protoId)==moneyPid?std::max(1L,item->item.charges):1;
}
bool pickupAllowed(Obj* item){
    if(!item || !item->IsItem() || item->owner || (item->flags&fo::ObjectFlag::NoRemove))return false;
    return game::item_weight(item)<=spare(player());
}
// RP attaches standard handlers even to ordinary unlocked doors. Resolve
// the live handler against this installation's scripts.lst. A script ID
// denotes an instance on the map, not a fixed index in the file.
bool ordinaryDoorScript(Obj* door){
    if(door->scriptId==-1)return true;
    if((unsigned(door->scriptId)>>24)!=3 || !world::scriptListInfo)return false;
    fo::ScriptInstance* instance=nullptr;
    if(game::scr_ptr(door->scriptId,&instance)!=0 || !instance ||
        (instance->selfObject && instance->selfObject!=door))return false;
    int index=instance->scriptIdx & 0xFFFFFF;
    if(index>=world::maxScriptNum)return false;
    const auto& entry=world::scriptListInfo[index];
    return !_strnicmp(entry.fileName,"ziwoddor",sizeof entry.fileName) ||
           !_strnicmp(entry.fileName,"zimtldor",sizeof entry.fileName);
}
bool normalDoor(Obj* o){
    if(!o || o->Type()!=fo::OBJ_TYPE_SCENERY || !shown(o) ||
        (o->flags&(fo::ObjectFlag::NoHighlight|fo::ObjectFlag::Hidden)))return false;
    fo::Proto* def=nullptr;
    if(!util::GetProto(o->protoId,&def) || !def || def->scenery.type!=fo::ScenerySubType::DOOR || def->scenery.scriptId!=-1)return false;
    return def->scenery.door.keyCode<=0 && !game::obj_is_locked(o) && !game::obj_lock_is_jammed(o) &&
        ordinaryDoorScript(o);
}
bool customDoor(Obj* portal){
    return enabled && lens.live && !inFight() && option(FastDoors) && normalDoor(portal);
}
// Called only on the protagonist branch of anim_can_use_door_. The rest of
// that function still checks body type, door type and lock state. The original
// path follower performs the animation and resumes the walk.
long __stdcall portalTest(Obj* obj){
    if(!enabled || !lens.live)return game::obj_portal_is_walk_thru(obj);
    if(inFight())return 0;
    return customDoor(obj)?1:game::obj_portal_is_walk_thru(obj);
}
#ifndef REFIT_PREVIEW
static __declspec(naked) void portalCall(){
    __asm {
        pushad
        push eax
        call portalTest
        mov [esp+28],eax
        popad
        retn
    }
}
void installPassage(){
    if(atCall(0x415E37,fo::funcoffs::obj_portal_is_walk_thru_))sfall::HookCall(0x415E37,portalCall);
}
#endif
Obj* carriedKey(Obj* who,Obj* target){
    if(!who || !target || sceneryKind(target)!=0 || !game::obj_is_locked(target))return nullptr;
    fo::Proto* gate=nullptr;
    if(!util::GetProto(target->protoId,&gate) || !gate || gate->scenery.door.keyCode<=0)return nullptr;
    int code=gate->scenery.door.keyCode;
    for(int i=0;i<who->invenSize;++i){
        auto* candidate=who->invenTable[i].object;fo::Proto* data=nullptr;
        if(candidate && game::item_get_type(candidate)==keyItem &&
            util::GetProto(candidate->protoId,&data) && data && data->item.key.keyCode==code)
            return candidate;
    }
    return nullptr;
}
enum class Interaction { Pick, Look, Open, Loot, Talk, Item, Key, Lock, Skills, Push, Approach };
bool interact(Obj* obj,Interaction action,int skill=-1){
    if(!inspectable(obj) || !canAct())return false;
    auto* who=player();
    auto type=fieldKind(obj);
    if(skill>=0){
        if(skill>=8 || skill==0)return false;
        return game::action_use_skill_on(who,obj,skillIds[skill])>=0;
    }
    switch(action){
        case Interaction::Pick:
            if(type!=Kind::Loose && type!=Kind::Cache)return false;
            if(!pickupAllowed(obj)){logbook.add(tr("Не удаётся взять   /   ","Cannot pick up   /   ")+nameOf(obj),amber);return false;}
            return game::action_get_an_object(who,obj)>=0;
        case Interaction::Look:
            if(game::obj_examine(who,obj)==-1)return game::obj_look_at(who,obj)>=0;
            return true;
        case Interaction::Talk:
            return !inFight() && type==Kind::Person && game::action_talk_to(who,obj)>=0;
        case Interaction::Loot:
            return type==Kind::Body && game::action_loot_container(who,obj)>=0;
        case Interaction::Key:
        case Interaction::Open:{
            if(action==Interaction::Key || option(AutoKeys)){
                if(auto* it=carriedKey(who,obj))return game::action_use_an_item_on_object(who,obj,it)>=0;
                if(action==Interaction::Key)return false;
            }
            if(type==Kind::Cache)return game::action_get_an_object(who,obj)>=0;
            if(exitTile(obj))return false;
            return game::action_use_an_object(who,obj)>=0;
        }
        case Interaction::Lock:return game::action_use_skill_on(who,obj,skillIds[1])>=0;
        case Interaction::Item:game::use_inventory_on(obj);return true;
        default:return false;
    }
}
} // namespace refit
