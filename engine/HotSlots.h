// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace refit {
constexpr int skillIds[]={8,9,10,11,6,7,12,13};
int skillArt(int n){return n>=0 && n<8?(10<<24)+28+skillIds[n]:-1;}
Str skillTitle(int n){
    if(n<0 || n>=8)return {};
    auto s=label(game::skill_name(skillIds[n]));
    return s.empty()?commands[Skill1+n].label:s;
}
int assignment(Obj* who,int slot){
    if(!who || slot<0 || slot>=10)return 0;
    int pid=pref('H',int(who->protoId&65535)*16+slot);
    return pid>=-8 && pid<0x1000000?pid:0;
}
void assign(Obj* who,int slot,int n){
    if(who && slot>=0 && slot<10 && n>=-8 && n<0x1000000)setPref('H',int(who->protoId&65535)*16+slot,n);
}
void swapAssignment(Obj* who,int a,int b){
    if(a<0 || a>=10 || b<0 || b>=10)return;
    int value=assignment(who,a);
    assign(who,a,assignment(who,b));assign(who,b,value);
}
struct HotItem{
    int pid=0,fid=0,kind=0,count=0,skill=-1;
    Obj* item=nullptr;
    Str title;
};
HotItem shortcut(Obj* who,int slot){
    HotItem h;int id=assignment(who,slot);
    if(id<0){
        h.skill=-id-1;h.fid=skillArt(h.skill);
        h.title=skillTitle(h.skill);h.count=1;
    }else if(id){
        fo::Proto* def=nullptr;
        if(util::GetProto(id,&def) && def){
            h.pid=id;h.fid=def->item.inventoryFid;h.kind=def->item.type;h.title=protoName(id);
            for(int i=0;i<who->invenSize;++i){
                auto& e=who->invenTable[i];
                if(e.object && e.object->protoId==id){
                    if(!h.item || e.object->flags&wornMask)h.item=e.object;
                    h.count+=e.count;
                }
            }
            for(int i=0;i<=2;++i)if(auto* it=gear(who,i)){
                if(it->protoId==id && !contains(who,it)){h.item=it;++h.count;}
            }
        }
    }
    return h;
}
void drawSlot(Canvas& c,Rect r,const HotItem& h,int n,bool hot,bool pressed,bool markKey=true){
    c.panel(119,{0,0,86,32},r,7,7,false);
    c.fill(r.inner(4),228);
    int margin=markKey?10:2;
    if(h.fid>0)c.fit(h.fid,{r.x+4,r.y+margin,r.w-8,r.h-margin-4},120);
    if(h.pid && !h.count)c.dim(r.inner(3));
    if(pressed || hot)c.rim(r.inner(2),pressed?amber:soft,olive);
    TextSize normal(100);
    if(markKey){
        auto key=keys.badge(Slot1+n,r.w-11);
        c.text({r.x+5,r.y+2,r.w-11,14},key,hot?green:brass,0,true);
    }
    if(h.pid && (h.count!=1 || h.kind==drug || h.kind==ammo))
        c.text({r.x+3,r.bottom()-18,r.w-8,14},num(h.count),h.count?cream:red,2,true);
}
} // namespace refit
