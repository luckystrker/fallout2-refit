// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace refit {
enum Landmark { Shop, Doctor, Pub, Inn, Building, Stair, Lift, Exit, Car, CountKinds };
constexpr Captions<9> placeTypes={{Phrase{"Торговля","Shop"},Phrase{"Врач","Doctor"},Phrase{"Бар","Bar"},Phrase{"Гостиница","Inn"},Phrase{"Здание","Building"},Phrase{"Лестница","Stairs"},Phrase{"Лифт","Elevator"},Phrase{"Переход","Exit"},Phrase{"Автомобиль","Car"}}};
constexpr Captions<9> markSigns={{"$","+",Phrase{"Б","B"},Phrase{"Н","I"},"*","^",Phrase{"Л","E"},">",Phrase{"А","C"}}};
int service(const Str& original) {
    auto s=upper(original);
    if(hasWord(s,{"МАГАЗИН","ОРУЖЕЙНАЯ","ЛАВКА","ТОРГОВАЯ","SUPPLIES","GENERAL STORE","GUNS","GUN SHOP","TRADING POST","MERCHANT"}))return Shop;
    if(hasWord(s,{"КЛИНИК","БОЛЬНИЦ","АПТЕКА","ЛЕЧЕБНИЦ","HOSPITAL","CLINIC","PHARMACY"}))return Doctor;
    if(s=="BAR" || s.find("BAR ")==0 || s=="БАР" || s.find("БАР ")==0 || hasWord(s,{" БАР ","САЛУН","КАБАК","ВЫВЕСКА БАРА","ТРАКТИР","SALOON","TAVERN"," BAR "," BAR SIGN"}))return Pub;
    if(s=="INN" || hasWord(s,{"ГОСТИНИЦ","ОТЕЛЬ","МОТЕЛЬ","HOTEL","MOTEL","INN "}))return Inn;
    if(hasWord(s,{"МЭРИЯ","БАНК","ШЕРИФ","РАТУША","ЦЕРКОВЬ","ПОЛИЦИЯ","БИБЛИОТЕКА","ТЮРЬМА","МАСТЕРСКАЯ","SHERIFF","TOWN HALL","LIBRARY","POLICE STATION","JAIL","CHURCH"}))return Building;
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
struct LocationTag {
    int tile=0,kind=0;
    Str name;
    int ordinal=0;
    Str sign()const{
        return Str(markSigns[kind])+(ordinal?num(ordinal):"");
    }
};
struct Survey {
    static constexpr int words=313;
    int floor=-1,previous=-1,stored=0;
    std::array<unsigned,words> ground{};
    std::vector<LocationTag> places;
    DWORD last=0;
    bool persistent=false;
    bool known(int idx)const {
        return unsigned(idx)<10000 && (ground[idx/32]&(1u<<(idx%32)))!=0;
    }
    // An older save already knows the static geometry marked Seen by Fallout.
    // Keep this separate from labels: a saved wall is not proof that a shop or
    // an NPC behind it was discovered. Do not infer a radius around a record.
    void readKnownGround(){
        if(!persistent || !inLocation() || !world::square[floorNo()])return;
        for(int tile=0;tile<40000;++tile) {
            if(!world::objectTable[tile])continue;
            tileObjects(tile,[&](Obj* o){
                if(!(o->flags&fo::ObjectFlag::Seen))return;
                if(o->Type()!=fo::OBJ_TYPE_WALL && o->Type()!=fo::OBJ_TYPE_SCENERY)return;
                int idx=groundIndex(tile);
                if(unsigned(idx)<10000)ground[idx/32]|=1u<<(idx%32);
            });
        }
    }
    void add(int tile,int type,Str title={}) {
        if(type<0 || type>=CountKinds || !validHex(tile))return;
        for(auto& tag:places)if(tag.kind==type && game::tile_dist(tile,tag.tile)<(type==Exit?1:3))return;
        if(title.empty() || type==Exit || type==Car || type==Stair || type==Lift)title=placeTypes[type];
        places.push_back({tile,type,std::move(title)});
    }
    void track(int type,int tile) {
        if (type<0 || type>Building || !validHex(tile) || floor<0)return;
        auto before=places.size();
        add(tile,type);
        if (!persistent)return;
        if(before!=places.size() && stored<96){
            setPref('l',floor*96+stored,(type<<16)|(tile+1));
            setPref('N',floor,++stored);
        }
        int area=currentArea();
        if(area>=0 && area<1024) {
            int id=0xf0000+area;int old=pref('L',id);
            if (!(old&(1<<type)))setPref('L',id,old|(1<<type));
        }
    }
    void enter() {
        int id=mapNo()*3+floorNo();
        if(id==floor)return;
        previous=-1;floor=id;places.clear();ground.fill(0);stored=0;
        // Temporary encounters share a map number. Never carry visibility from
        // a previous random encounter into a fresh use of that same map.
        persistent=mapNo()>=0 && mapNo()<std::min(1024L,world::getInt(FO_VAR_wmMaxMapNum)) && game::wmMapIdxIsSaveable(mapNo())!=0;
        if(persistent) {
            for(int w=0;w<words;w++)ground[w]=unsigned(pref('G',floor*words+w));
            readKnownGround();
            // Accept single-service records from the first preview as well.
            for(int i=0;i<=Building;i++)add(pref('L',floor*8+i)-1,i);
            stored=limit(pref('N',floor),0,96);
            for(int i=0;i<stored;++i){
                unsigned tag=pref('l',floor*96+i);
                if((tag>>16)<=Building)add(int(tag&65535)-1,int(tag>>16));
            }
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
    void observeTrade(Obj* p,const Str& name,const Str& spoken){
        // Only the current speaker and an offer actually shown to the player.
        // Third-party mentions ("ask the doctor") and future replies do not count.
        if(!p || !p->IsCritter() || isMember(p) || !shown(p))return;
        auto title=upper(name),said=upper(spoken);
        if(title=="DOCTOR" || title=="DOC" || title.find("DOCTOR ")==0 || title.find("DR. ")==0 ||
            hasWord(said,{"I CAN HEAL YOU","I CAN PATCH YOU UP","I'M THE LOCAL DOCTOR","I CAN TREAT YOUR WOUNDS"}) ||
            title=="ВРАЧ" || title.find("ДОКТОР ")==0 || title=="ДОКТОР" ||
            hasWord(said,{"МОГУ ВЫЛЕЧИТЬ","МОГУ ТЕБЯ ВЫЛЕЧИТЬ","ВЫЛЕЧУ ТЕБЯ","МОГУ ПОДЛЕЧИТЬ","Я МЕСТНЫЙ ВРАЧ"}))
            rememberService(p,Doctor);
        if(title=="BARTENDER" || title=="BARMAID" || title=="BARKEEP" ||
            hasWord(said,{"WHAT ARE YOU DRINKING","WHAT'LL YOU HAVE TO DRINK","WHAT CAN I POUR YOU","WHAT DO YOU WANT TO DRINK"}) ||
            title=="БАРМЕН" || title=="БАРМЕНША" || title=="ТРАКТИРЩИК" ||
            hasWord(said,{"ЧТО БУДЕШЬ ПИТЬ","ЧЕГО НАЛИТЬ","ЧТО НАЛИТЬ","ЧТО ТЕБЕ НАЛИТЬ"}))
            rememberService(p,Pub);
        if(title=="INNKEEPER" || title=="HOTEL CLERK" || title=="INN KEEPER" ||
            hasWord(said,{"I CAN RENT YOU A ROOM","A ROOM FOR THE NIGHT IS","A ROOM COSTS","A ROOM FOR THE NIGHT WILL"}) ||
            title=="ХОЗЯИН ГОСТИНИЦЫ" || title=="ХОЗЯЙКА ГОСТИНИЦЫ" ||
            hasWord(said,{"МОГУ СДАТЬ КОМНАТУ","КОМНАТА СТОИТ","КОМНАТУ НА НОЧЬ ЗА","НОЧЛЕГ СТОИТ","ЗА НОЧЬ В НОМЕРЕ"}))
            rememberService(p,Inn);
    }
    void rememberService(Obj* p,int kind) {
        if (kind<0 || kind>Building || !inLocation() || !shown(p) || isMember(p))return;
        enter();track(kind,p->tile);
    }
};
Survey survey;
int services(int area) {return area>=0 && area<1024?pref('L',0xf0000+area):0;}
} // namespace refit
