// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace refit {
enum Landmark { Shop, Doctor, Pub, Inn, Building, Stair, Lift, Exit, Car, CountKinds };
const char* placeTypes[]={"Торговля","Врач","Бар","Гостиница","Здание","Лестница","Лифт","Переход","Автомобиль"};
const char* markSigns[]={"$","+","Б","Н","*","^","Л",">","А"};
int service(const Str& original) {
    auto s=upper(original);
    if(hasWord(s,{"МАГАЗИН","ОРУЖЕЙНАЯ","ЛАВКА","ТОРГОВАЯ","SUPPLIES","GENERAL STORE","GUNS"}))return Shop;
    if(hasWord(s,{"КЛИНИК","БОЛЬНИЦ","АПТЕКА","ЛЕЧЕБНИЦ","HOSPITAL","CLINIC"}))return Doctor;
    if(s=="БАР" || hasWord(s,{"БАР ","САЛУН","КАБАК","ВЫВЕСКА БАРА","ТРАКТИР","SALOON","TAVERN"}))return Pub;
    if(hasWord(s,{"ГОСТИНИЦ","ОТЕЛЬ","МОТЕЛЬ","HOTEL","MOTEL","INN "}))return Inn;
    if(hasWord(s,{"МЭРИЯ","БАНК","ШЕРИФ","РАТУША","ЦЕРКОВЬ","ПОЛИЦИЯ","БИБЛИОТЕКА","ТЮРЬМА","МАСТЕРСКАЯ","SHERIFF","TOWN HALL"}))return Building;
    return -1;
}
int landmark(Obj* o) {
    if(!o || (o->flags&(fo::ObjectFlag::Hidden|fo::ObjectFlag::NoHighlight)))return -1;
    if(exitTile(o))return Exit;
    if(o->protoId==455)return Car;
    if(o->Type()!=fo::OBJ_TYPE_SCENERY)return -1;
    int t=sceneryKind(o);
    if(t==2)return Lift;
    if(t==1 || t==3 || t==4)return Stair;
    if(t==0 || t==5)return service(nameOf(o));
    return -1;
}
struct LocationTag {int tile=0,kind=0;Str name;};
struct Survey {
    static constexpr int words=313;
    int floor=-1,previous=-1;
    std::array<unsigned,words> ground{};
    std::vector<LocationTag> places;
    DWORD last=0;
    bool persistent=false;
    bool known(int idx)const {
        return unsigned(idx)<10000 && (ground[idx/32]&(1u<<(idx%32)))!=0;
    }
    void add(int tile,int type,Str title={}) {
        if(type<0 || type>=CountKinds || !validHex(tile))return;
        for(auto& tag:places)if(tag.kind==type && game::tile_dist(tile,tag.tile)<(type==Exit?7:3))return;
        if(title.empty() || type==Exit || type==Car || type==Stair || type==Lift)title=placeTypes[type];
        places.push_back({tile,type,std::move(title)});
    }
    void track(int type,int tile) {
        if (type<0 || type>Building || !validHex(tile) || floor<0)return;
        add(tile,type);
        if (!persistent)return;
        setPref('L',floor*8+type,tile+1);
        int area=currentArea();
        if(area>=0 && area<1024) {
            int id=0xf0000+area;int old=pref('L',id);
            if (!(old&(1<<type)))setPref('L',id,old|(1<<type));
        }
    }
    void enter() {
        int id=mapNo()*3+floorNo();
        if(id==floor)return;
        previous=-1;floor=id;places.clear();ground.fill(0);
        // Temporary encounters share a map number. Never carry visibility from
        // a previous random encounter into a fresh use of that same map.
        persistent=mapNo()>=0 && mapNo()<std::min(1024L,world::getInt(FO_VAR_wmMaxMapNum)) && game::wmMapIdxIsSaveable(mapNo())!=0;
        if(persistent) {
            for(int w=0;w<words;w++)ground[w]=unsigned(pref('G',floor*words+w));
            for(int i=0;i<=Building;i++)add(pref('L',floor*8+i)-1,i);
        }
    }
    void visit(bool force=false) {
        if(!inLocation() || !world::square[floorNo()])return;
        if(!force && (nowMs()-last)<90)return;
        last=nowMs();
        enter();
        int t=player()->tile;
        if(t==previous && !force)return;
        previous=t;
        std::array<bool,words> dirty{};
        around(t,10,[&](int hex){
            Obj* block=obstruction(player(),hex);
            if(block && block->tile!=hex)return;
            int square=groundIndex(hex);
            if(unsigned(square)<10000 && !known(square)) {
                ground[square/32]|=1u<<(square%32);
                dirty[square/32]=true;
            }
            tileObjects(hex,[&](Obj* o){
                if ((block && block!=o) || !onScreen(o))return;
                int type=landmark(o);
                if (type<0)return;
                if (type<=Building)track(type,hex);else add(hex,type);
            });
        });
        if(persistent)for(int w=0;w<words;w++)if(dirty[w])setPref('G',floor*words+w,int(ground[w]));
    }
    void rememberService(Obj* p,int kind) {
        if (kind<0 || kind>Building || !inLocation() || !shown(p) || isMember(p))return;
        enter();track(kind,p->tile);
    }
};
Survey survey;
int services(int area) {return area>=0 && area<1024?pref('L',0xf0000+area):0;}
} // namespace refit
