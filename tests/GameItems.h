// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
// The engine splits a stack by copying the *remainder*. If cards are merged,
// the incoming object becomes the representative of the resulting stack.
namespace preview {
int refusedAt=-1,moved=0,failTransaction=0;
long mx=0,my=0;
int tapped=0;
void sync(Obj* p) {
    auto& b=bags[p];
    p->invenTable=b.empty()?nullptr:b.data();
    p->invenSize=p->invenMax=int(b.size());
}
Obj* split(Obj* item) {
    objects.push_back(*item);
    auto& copy=objects.back();
    copy.id=10000+int(objects.size());return &copy;
}
namespace func {
bool ai_can_use_weapon(Obj*,Obj*,unsigned long) {return true;}
long inven_wield(Obj* p,Obj* a,long right) {
    worn[p][item_get_type(a)==0?0:right?1:2]=a;return 0;
}
long inven_unwield(Obj* p,long right){worn[p][right?1:2]=nullptr;return 0;}
long item_add_force(Obj* p,Obj* a,long n) {
    if (!p || !a || n<=0) return -1;
    auto& v=bags[p];
    for(auto& s:v) if (s.object->protoId==a->protoId && s.object->flags==a->flags) {
        s.object=a;s.count+=n;sync(p);return 0;
    }
    v.push_back({a,n});sync(p);return 0;
}
long item_add_mult(Obj* p,Obj* a,long n){return item_add_force(p,a,n);}
long item_remove_mult(Obj* p,Obj* a,long n) {
    auto& v=bags[p];
    for(auto it=v.begin();it!=v.end();++it) if (it->object==a && n>0 && it->count>=n) {
        if (it->count==n) v.erase(it);
        else {it->object=split(a);it->count-=n;}
        sync(p);return 0;
    }
    return -1;
}
long item_move_force(Obj* from,Obj* to,Obj* a,long n) {
    if (++moved==refusedAt || item_remove_mult(from,a,n)) return -1;
    return item_add_force(to,a,n);
}
long item_move(Obj* from,Obj* to,Obj* a,long n) { return item_move_force(from,to,a,n); }
long barter_attempt_transaction(Obj* p,Obj* sell,Obj* merchant,Obj* buy) {
    if (failTransaction) return -1;
    for (auto side:{std::make_pair(sell,merchant),std::make_pair(buy,p)}) {
        auto* src=side.first;
        while (src->invenSize) {
            auto first=src->invenTable[0];
            if(item_move_force(src,side.second,first.object,first.count)) return -1;
        }
    }
    return 0;
}
void switch_hand(Obj* o,Obj** dst,Obj** src,long) {
    if (src) {*src=*dst;*dst=o;}
    else if (!item_remove_mult(var::inven_dude,o,1)) {
        if (*dst) item_add_mult(var::inven_dude,*dst,1);
        *dst=o;
    }
}
long obj_connect(Obj*,long,long,RECT*){return 0;}
void gsound_play_sfx_file(const char*) {}
long item_d_take_drug(Obj* p,Obj*) {p->critter.health+=5;return 1;}
long item_w_can_reload(Obj* w,Obj* a) {
    return w && a && item_get_type(w)==3 && item_get_type(a)==4 &&
        proto[w->protoId].item.weapon.maxAmmo>0 && (!w->item.charges || w->item.ammoPid==a->protoId);
}
long item_w_reload(Obj* w,Obj* a) {
    long n=std::min(item_w_max_ammo(w)-w->item.charges,a->item.charges);
    if (n<=0 || !item_w_can_reload(w,a)) return -1;
    w->item.charges+=n;w->item.ammoPid=a->protoId;a->item.charges-=n;
    return a->item.charges;
}
long item_w_can_unload(Obj* a){return item_get_type(a)==3 && a->item.charges>0;}
Obj* item_w_unload(Obj* o) {
    if(!item_w_can_unload(o)) return nullptr;
    Obj* a=split(o);a->protoId=o->item.ammoPid;
    o->item.charges=0;
    return a;
}
void mouse_get_position(long* x,long* y){*x=mx;*y=my;}
long obj_destroy(Obj*) {return 0;}
void obj_drop(Obj* p,Obj* o){item_remove_mult(p,o,1);}
long win_add(long,long,long,long,long,long){return -1;}
void win_show(unsigned long){}
void win_hide(unsigned long){}
void win_draw(unsigned long){}
void win_delete(unsigned long){}
void adjust_ac(Obj*,Obj*,Obj*){}
void adjust_fid(){}
void inven_update_lighting(Obj*){}
long obj_action_can_use(Obj*){return 0;}
long obj_disconnect(Obj*,fo::BoundRect*){return 0;}
long protinst_use_item(Obj*,Obj*){return 0;}
}
}
namespace sfall {
void RefitPrice(long& pc,long& npc) {
    pc=preview::func::item_total_cost(preview::var::ptable);
    npc=preview::func::barter_compute_value(nullptr,nullptr);
}
bool IsGameLoaded(){return true;}
void __stdcall TapKey(unsigned long key){preview::tapped=key;}
}
