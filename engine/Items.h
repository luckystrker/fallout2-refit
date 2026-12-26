// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

namespace refit {
constexpr int moneyPid=41;
constexpr int wornMask=0x07000000;
constexpr int listRows=9;
enum ItemCategory { All, Weapons, Armor, Ammo, Aid, Quest, Other };
constexpr Captions<7> categories={{Phrase{"Все","All"},Phrase{"Оружие","Weapons"},Phrase{"Броня","Armor"},Phrase{"Патроны","Ammo"},Phrase{"Лечение","Meds"},Phrase{"Задания","Quests"},Phrase{"Разное","Misc"}}};
constexpr Captions<6> sortNames={{Phrase{"Порядок","Original"},Phrase{"Название","Name"},Phrase{"Вес","Weight"},Phrase{"Цена","Value"},Phrase{"Цена / вес","Value / wt."},Phrase{"Количество","Quantity"}}};
constexpr Captions<3> extraNames={{Phrase{"Все вещи","All items"},Phrase{"Избранное","Favorites"},Phrase{"На продажу","For sale"}}};
constexpr Captions<3> slots={{Phrase{"Броня","Armor"},Phrase{"Правая рука","Right hand"},Phrase{"Левая рука","Left hand"}}};
enum ItemKind { armor,container,drug,weapon,ammo,misc,keyItem };

bool storyItem(int pid,int kind) {
    // RP 2.3.3. Prefer a conservative warning for rare quest-related objects.
    // A quest item may still be handed to a party member or traded individually.
    static const std::unordered_set<int> ids{
        55,56,57,58,78,82,83,89,96,97,99,105,114,119,123,140,141,142,
        164,190,191,192,193,194,195,196,212,213,215,216,217,221,222,223,224,
        227,228,229,230,231,237,238,251,252,253,254,255,256,257,258,260,261,
        263,264,266,267,269,275,279,281,282,286,294,298,301,302,303,305,306,
        307,309,312,321,322,323,324,329,333,334,335,336,337,338,339,340,341,
        342,343,356,364,366,373,377,413,414,417,418,419,422,428,430,431,432,
        438,440,441,442,443,444,445,446,447,448,450,451,452,453,454,456,457,
        458,459,460,461,462,463,464,465,466,468,472,476,477,478,479,484,485,
        487,488,490,491,492,493,495,499,503,504,505,506,516,523,529,532,537,
        538,539,540,541,543,544,545,555,557,559,560,561,563,564,565,566,568,
        573,580,592,596,
        278,420,467,494,508,509,572
    };
    return kind==keyItem || ids.count(pid)!=0;
}
Str attackLabel(int flags,int mode=0) {
    const char* names[]={"",tr("Удар","Punch"),tr("Ногой","Kick"),tr("Замах","Swing"),tr("Укол","Thrust"),tr("Бросок","Throw"),tr("Одиночный","Single"),tr("Очередь","Burst"),tr("Струя","Flame")};
    int n=(flags>>(mode*4))&15;
    return n<9?names[n]:"";
}
Str attacks(fo::Proto::Item& it) {
    if(it.type!=weapon) return "";
    Str first=attackLabel(it.flagsExt), second=attackLabel(it.flagsExt,1);
    if (first.empty()) first=tr("Атака","Attack");
    first+=" "+num(it.weapon.movePointCost[0]);
    if (!second.empty()) first+="   "+second+" "+num(it.weapon.movePointCost[1]);
    return first+tr(" ОД"," AP");
}
int groupOf(int pid,int kind) {
    if (storyItem(pid,kind)) return Quest;
    if (kind==weapon) return Weapons;
    if (kind==armor) return Armor;
    if (kind==ammo) return Ammo;
    if (kind==drug || pid==47 || pid==91 || pid==408 || pid==409) return Aid;
    return Other;
}
bool inFight() {return (sfall::GetLoopFlags()&sfall::COMBAT)!=0;}
Obj* player() {return world::obj_dude;}
Str protoName(int pid,int description=0) {
    return pid>0?label(game::proto_get_msg_info(pid,description)):"";
}
Str nameOf(Obj* p) {
    if (!p) return "";
    if (p->IsCritter()) return label(game::critter_name(p));
    return protoName(p->protoId);
}
int stat(Obj* p,int i) {return p && p->IsCritter()?game::stat_level(p,i):0;}
int burden(Obj* p) {return p?game::item_total_weight(p):0;}
int spare(Obj* p) {return stat(p,12)-burden(p);}
bool contains(Obj* bag,Obj* what,int qty=1) {
    if (!bag || !what || qty<1) return false;
    for (int i=0;i<bag->invenSize;i++) {
        const auto& cell=bag->invenTable[i];
        if (cell.object==what) return cell.count>=qty;
    }
    return false;
}
int quantityOf(Obj* bag,int pid) {
    if (!bag) return 0;
    int tally=0;
    for (int i=0;i<bag->invenSize;i++) {
        const auto& cell=bag->invenTable[i];
        if (cell.object && cell.object->protoId==pid) tally+=cell.count;
    }
    return tally;
}
// Remember the individual weapon, including two copies of the same PID.
// A different object reusing a short lookup key does not inherit the choice.
int gunKey(Obj* gun){
    unsigned n=unsigned(gun->id);
    return int((n^(n>>20)*40503u)&0xfffffu);
}
int rememberedAmmo(Obj* gun){
    if(!gun || !gun->id)return 0;
    int k=gunKey(gun);
    return pref('W',k)==gun->id && pref('w',k)==gun->protoId?pref('B',k):0;
}
void rememberAmmo(Obj* gun,int pid){
    if(!gun || !gun->id || pid<=0)return;
    int k=gunKey(gun);setPref('W',k,gun->id);setPref('w',k,gun->protoId);setPref('B',k,pid);
}
int roundsOf(Obj* bag,int pid) {
    if (!bag || pid<=0) return 0;
    fo::Proto* description=nullptr;
    if (!util::GetProto(pid,&description) || description->item.type!=ammo) return 0;
    int qty=0,pack=description->item.ammo.packSize;
    for (int i=0;i<bag->invenSize;i++) {
        auto& cell=bag->invenTable[i];
        if (cell.object && cell.object->protoId==pid)
            qty+=std::max(0L,cell.count-1)*pack+cell.object->item.charges;
    }
    return qty;
}
std::vector<Obj*> party() {
    std::vector<Obj*> team;
    if (player()) team.push_back(player());
    for (DWORD i=0;world::partyMemberList && i<world::partyMemberCount;++i) {
        Obj* p=world::partyMemberList[i].object;
        if (p && p!=player() && p->IsCritter() && !p->critter.IsDead() && !(p->flags&1))
            team.push_back(p);
    }
    return team;
}
bool isMember(Obj* p) {
    auto list=party();
    return std::find(list.begin(),list.end(),p)!=list.end();
}
Obj* person(int index) {
    auto team=party();
    return unsigned(index)<team.size()?team[index]:player();
}
int partyMoney() {
    int n=0;
    for (Obj* m:party()) n+=game::item_caps_total(m);
    return n;
}
Obj* gear(Obj* owner,int slot) {
    return owner && slot>=0 && slot<=2?util::GetItemPtrSlot(owner,static_cast<fo::InvenType>(slot)):nullptr;
}
Obj*& wornSlot(int slot) {
    if (slot==0) return world::i_worn;
    return slot==1?world::i_rhand:world::i_lhand;
}
bool heldBy(Obj* who,Obj* obj) {
    return obj && (obj->flags&wornMask || obj==gear(who,0) || obj==gear(who,1) || obj==gear(who,2));
}

struct Row {
    Obj* bag=nullptr;
    Obj* it=nullptr;
    int id=0,pid=0,fid=0,kind=-1,qty=0,weight=0,price=0,cat=All;
    bool locked=false,fav=false,junk=false,protectedItem=false;
    // Only filled while bartering. Never change the item's underlying value.
    int quoteEach=-1,quoteStack=-1;
    int unitPrice()const{return quoteEach<0?price:quoteEach;}
    int totalPrice()const{return quoteStack<0?stackCost():quoteStack;}
    // Only the representative ammunition pack can be partly empty. The
    // remaining packs are full, even when we reserve that first pack for sale.
    int firstRounds=0,packSize=0,packCost=0;
    int rounds() const {return firstRounds+std::max(qty-1,0)*packSize;}
    int stackCost() const {
        int64_t total=qty>0?int64_t(price)+int64_t(qty-1)*(kind==ammo?packCost:price):0;
        return int(std::clamp<int64_t>(total,0,INT_MAX));
    }
    void reserve(int n){
        qty-=n;
        if(n>0 && kind==ammo && qty>0){firstRounds=packSize;price=packCost;}
    }
    Str title;
    bool valid() const {return it && contains(bag,it) && it->id==id && it->protoId==pid;}
};
bool canBindItem(const Row& row) {
    return row.it && row.pid!=moneyPid && row.kind!=container && isMember(row.bag);
}
Row describe(Obj* bag,Obj* it,int count=1) {
    Row row;
    if (!it || it->Type()!=fo::OBJ_TYPE_ITEM) return row;
    fo::Proto* proto=nullptr;
    if (!util::GetProto(it->protoId,&proto)) return row;
    row.it=it; row.bag=bag; row.id=it->id; row.pid=it->protoId;
    row.kind=proto->item.type;
    row.cat=groupOf(row.pid,row.kind);
    row.fid=proto->item.inventoryFid;
    row.qty=count; row.weight=game::item_weight(it); row.price=game::item_cost(it);
    if (row.kind==ammo) {
        row.firstRounds=it->item.charges;
        row.packSize=proto->item.ammo.packSize;
        row.packCost=proto->item.cost;
    }
    row.title=nameOf(it);
    row.locked=(it->flags&wornMask)!=0;
    row.fav=pref('F',row.pid)!=0;
    row.protectedItem=(it->flags&fo::ObjectFlag::Used)!=0 || row.cat==Quest || row.fav || row.locked || row.pid==moneyPid || row.kind==container;
    row.junk=!row.protectedItem && (pref('J',row.pid) || (row.id!=0 && pref('i',row.id)==row.id && pref('j',row.id)==row.pid));
    return row;
}

struct BagList {
    std::vector<Row> rows;
    std::vector<std::pair<int,int>> path;
    Str query;
    int start=0,cursor=0,cat=0,show=0,order=0,prefIndex=0;
    bool reverse=false;
    void load(int context) {
        prefIndex=context;
        order=limit(pref('S',context),0,5);
        reverse=pref('D',context)!=0;
    }
    void save() {setPref('S',prefIndex,order);setPref('D',prefIndex,reverse);}
    void reset() {start=cursor=0;}
    void clearFilters() {query.clear(); cat=show=0;reset();}
    Obj* resolve(Obj* bag) {
        for (size_t i=0;i<path.size();++i) {
            Obj* sub=nullptr;
            for (int j=0;bag && j<bag->invenSize;++j) {
                Obj* obj=bag->invenTable[j].object;
                if (obj && obj->id==path[i].first && obj->protoId==path[i].second && game::item_get_type(obj)==container) {sub=obj;break;}
            }
            if (!sub) {path.resize(i);break;}
            bag=sub;
        }
        return bag;
    }
    void add(Obj* owner) {
        if (!owner) return;
        Str filter=searchKey(query);
        for (int i=0;i<owner->invenSize;++i) {
            auto cell=owner->invenTable[i];
            auto* it=cell.object;
            if (!it || it->flags&1 || cell.count<=0 || it->Type()!=fo::OBJ_TYPE_ITEM) continue;
            auto row=describe(owner,it,cell.count);
            if (!row.it || row.locked || (cat && cat!=row.cat) || (show==1 && !row.fav) || (show==2 && !row.junk)) continue;
            if (!filter.empty() && searchKey(row.title).find(filter)==Str::npos) continue;
            rows.push_back(std::move(row));
        }
    }
    void select(int idx,int count=listRows) {
        cursor=limit(idx,0,int(rows.size())-1);
        start=limit(start,0,int(rows.size())-count);
        if (cursor<start) start=cursor;
        if (cursor>=start+count) start=cursor-count+1;
    }
    void finish(int count=listRows) {
        if (order) std::stable_sort(rows.begin(),rows.end(),[this](const Row& a,const Row& b){
            switch (order) {
            case 1: return normalized(a.title)<normalized(b.title);
            case 2: return int64_t(a.weight)*a.qty<int64_t(b.weight)*b.qty;
            case 3: return a.unitPrice()<b.unitPrice();
            case 4: return a.unitPrice()*int64_t(std::max(b.weight,1))<b.unitPrice()*int64_t(std::max(a.weight,1));
            default: return a.qty<b.qty;
            }
        });
        if (reverse) std::reverse(rows.begin(),rows.end());
        select(cursor,count);
    }
    Row chosen() const {return unsigned(cursor)<rows.size()?rows[cursor]:Row{};}
};
struct Inventory {
    BagList list[4];
    int owner=0,recipient=0,hand=1,focus=0,edit=-1,equip=-1;
    bool group=false,twoBags=false,drawer=false,tradeCard=false;
    bool compact() const {return canvas().w<1100;}
    bool modal() const {return popup || bind || quantity || details || picker;}
    int popupX=0,popupY=0,quantity=0,detailOffset=0,detailLimit=0;
    bool popup=false,bind=false,numberInput=false,details=false,picker=false;
    Act pending;
    // A second click on the action button must not act on the next stack.
    Obj* buttonOwner=nullptr;
    int buttonPid=0;
    int rotation=3;
    DWORD nextTurn=0;
    void resetModal() {popup=bind=numberInput=details=picker=false; quantity=0;pending={};}
    void fresh() {equip=-1;detailOffset=detailLimit=0;resetModal();}
    Obj* who() const {return person(owner);}
    Obj* receiver() const {return person(recipient);}
    Obj* sourceMember()const {
        auto* member=list[0].chosen().bag;
        return group && isMember(member)?member:who();
    }
    Obj* outgoing() {
        if(twoBags)return focus==1?list[0].resolve(who()):receiver();
        if(focus==1)return who();
        if(!list[0].path.empty())return who();
        if(group && receiver()==sourceMember() && who()!=sourceMember())return who();
        return receiver();
    }
    Obj* comparison() const {
        if (ui.kind==Screen::Inventory && focus==1) return receiver();
        if (group && ui.kind==Screen::Inventory && isMember(list[0].chosen().bag)) return list[0].chosen().bag;
        return who();
    }
    Row selected() const {return equip>=0?describe(who(),gear(who(),equip)):list[focus].chosen();}
    void init() {
        *this=Inventory{};
        recipient=party().size()>1?1:0;
        nextTurn=nowMs()+450;
        hand=game::intface_is_item_right_hand()?1:2;
        int context=int(ui.kind)*4;
        for (int i=0;i<4;++i) list[i].load(context+i);
    }
    void rebuild();
};
Inventory bag;
int inventoryMember=-1;
DWORD inventoryRequested=0;
void requestInventory(Obj* member){
    inventoryMember=member?member->id:-1;inventoryRequested=nowMs();
}
Str statsPair(int x,int y) {return num(x)+"/"+num(y);}
void itemIcon(const Row& row,Rect r,int scale=100) {
    if (row.it && row.fid>0) canvas().fit(row.fid,r,scale);
}
} // namespace refit
