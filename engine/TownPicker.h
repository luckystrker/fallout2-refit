// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace refit {
// Fallout enters the town loop only for a discovered city with a town map.
// The first visit, the car, scripts and map changes stay in the engine.
bool townRouting=false,markerRouting=false;
Str townServices(int id){
    int known=services(id);
    Str labels;
    for(int n=Shop;n<=Inn;++n)if(known&(1<<n)){if(!labels.empty())labels+=" / ";labels+=placeTypes[n];}
    return labels.empty()?tr("Нет известных услуг","No known services"):labels;
}
struct TownPicker {
    struct Door {int slot,x,y;Str name;};
    int area=-1,art=-1,cursor=0,reply=-1;
    std::vector<Door> doors;
    static const CityRecord* city(int id){
        auto* base=reinterpret_cast<const CityRecord*>(world::wmAreaInfoList);
        int n=world::getInt(FO_VAR_wmMaxAreaNum);
        if(id<0 || id>=n || n>512 || !base || id!=int(world::WorldMapCurrArea))return nullptr;
        auto& t=base[id];
        return t.id==id && t.entrances>=0 && t.entrances<=10 && t.visited==2 && t.mapFid!=-1?&t:nullptr;
    }
    static bool visible(const CityRecord* t,int slot){
        if(!t || slot<0 || slot>=t->entrances)return false;
        auto& d=t->entrance[slot];
        return d[0] && d[1]>=0 && d[2]>=0 && d[3]>=0;
    }
    bool begin(int id){
        *this=TownPicker{};
        auto* t=city(id);
        if(!t)return false;
        area=id;art=t->mapFid;
        for(int i=0;i<t->entrances;++i){
            if(!visible(t,i))continue;
            auto& d=t->entrance[i];
            Str title=msg(19,200+10*id+i); // WORLDMAP.MSG, not MAP.MSG
            if(title.empty())title=tr("Вход ","Entrance ")+num(i+1);
            doors.push_back({i,int(d[1]),int(d[2]),title});
        }
        ui.status.clear();ui.events.clear();ui.previous={};ui.dirty=true;
        return true;
    }
    void confirm(){
        if(cursor<0 || cursor>=int(doors.size()))return;
        if(!visible(city(area),doors[cursor].slot)){reply=27;return;}
        // Give the original selector the actual entrance index. The index
        // in our visible list may differ when an exit has not been found.
        reply='1'+doors[cursor].slot;
    }
    int result(){
        if(reply>=0 && reply!=27 && !visible(city(area),reply-'1'))reply=27;
        int key=reply;reply=-1;return key;
    }
    void step(int delta){
        int n=int(doors.size());
        if(n)cursor=(cursor+n+delta%n)%n;
    }
    void key(int scan){
        if(scan==DIK_ESCAPE || scan==DIK_T || scan==DIK_W)reply=27;
        if(scan==DIK_UP || scan==DIK_LEFT)step(-1);
        if(scan==DIK_DOWN || scan==DIK_RIGHT)step(1);
        if(scan==DIK_RETURN)confirm();
        if(scan>=DIK_1 && scan<=DIK_0 && scan-DIK_1<int(doors.size())){
            cursor=scan-DIK_1;confirm();
        }
    }
    void click(Act a,bool other,bool twice){
        if(other || a.v==Verb::Back){reply=27;return;}
        if(a.v==Verb::Confirm)confirm();
        if(a.v==Verb::Entrance && unsigned(a.n)<doors.size()){
            cursor=a.n;
            if(twice || a.pane)confirm();
        }
    }
    void draw(Rect chart,Rect panel)const{
        auto& c=canvas();TextSize normal(100);
        const auto& image=sprites.get(art);
        c.fill(chart,black);
        int w=0,h=0;
        if(image.width && image.height){
            double fit=std::min((chart.w-4.)/image.width,(chart.h-4.)/image.height);
            w=std::max(1,int(image.width*fit));h=std::max(1,int(image.height*fit));
            Rect region{chart.cx()-w/2,chart.cy()-h/2,w,h};
            c.patch(image,{0,0,image.width,image.height},region);
            c.rim({region.x-1,region.y-1,w+2,h+2},87,71);
        }
        int x=panel.x+10,y=panel.y+7,span=panel.w-20;
        {Font heading(103);c.text({x,y,span,35},upper(areaName(area)),green,1,true);}
        c.text({x,y+38,span,24},tr("Выберите район","Choose an entrance"),sand,1);
        c.line(x,y+66,x+span-1,y+66,90);
        int top=y+74,pitch=std::min(43,330/std::max(1,int(doors.size())));
        if(doors.empty())c.paragraph({x+6,top+18,span-12,85},tr("Нет известных входов. Вернитесь на карту мира.","No entrances discovered. Return to the world map."),olive);
        for(int i=0;i<int(doors.size());++i){
            auto& door=doors[i];
            bool selected=i==cursor,hot=ui.over.v==Verb::Entrance && ui.over.n==i;
            Str label="["+num((i+1)%10)+"]   "+door.name;
            Rect r{x,top+pitch*i,span,pitch-4};
            ui.keycap(r,{Verb::Entrance,i},label,door.name,selected);
            if(!w || !h)continue;
            // Town coordinates include the original 22 x 21 window inset.
            int mx=chart.cx()-w/2+(door.x-22+8)*w/image.width;
            int my=chart.cy()-h/2+(door.y-21+8)*h/image.height;
            Rect hit{limit(mx-14,chart.x+1,chart.right()-31),limit(my-14,chart.y+1,chart.bottom()-31),29,29};
            if(hot || selected)c.rim(hit,cream,brass);
            c.fit(artBase+(hot || selected?168:139),hit.inner(2),160);
            Rect index{limit(mx+14,chart.x,chart.right()-20),limit(my-11,chart.y,chart.bottom()-21),19,20};
            c.fill(index,100);
            c.text(index,num((i+1)%10),hot || selected?cream:green,1,true);
            ui.add(hit,{Verb::Entrance,i,1},door.name);
            ui.add(index,{Verb::Entrance,i,1},door.name);
        }
        if(!doors.empty() && top+int(doors.size())*pitch+80<panel.bottom()){
            int at=panel.bottom()-78;
            c.line(x,at,x+span-1,at,90);
            c.text({x,at+9,span,24},tr("Активных заданий   ","Active quests   ")+num(quests.count(area)),soft,1);
            c.text({x,at+36,span,24},townServices(area),olive,1);
        }
        ui.keycap({panel.x,551,90,37},{Verb::Back},tr("Назад","Back"),tr("Карта мира   [Esc]","World map   [Esc]"));
        ui.action({panel.x+95,551,panel.w-95,37},{Verb::Confirm},tr("Войти","Enter"),0,
            tr("Войти в выбранный район   [Enter]","Enter selected area   [Enter]"),!doors.empty());
        c.slit({20,c.h-42,chart.w,26});
        c.text({26,c.h-42,chart.w-12,26},doors.empty()?tr("Карта мира","World map"):tr("Выберите вход на карте или нажмите его номер","Click a marker or press its number"),green,1,true);
    }
};
} // namespace refit
