// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace refit {
// Read the current town positions, including script changes and the parked car.
// The 1.02d table has ten entrances with seven fields each.
struct CityRecord {
    char name[40];
    long id,x,y,size,state,locked,visited,mapFid,labelFid,entrances;
    long entrance[10][7];
};
static_assert(sizeof(CityRecord)==360,"City layout");
struct Town {int id=-1,x=0,y=0,size=0;Str title;};
struct Journey {
    int minutes=0,gas=0,distance=0;
    bool unknown=false;
    Str duration()const{
        int days=minutes/1440,hours=minutes/60%24;
        return (days?num(days)+tr(" д. "," d "):"")+(hours?num(hours)+tr(" ч. "," h "):"")+(minutes%60 || (!days && !hours)?num(minutes%60)+tr(" мин."," min"):"");
    }
    Str length()const{return num(distance/10)+tr(",",".")+num(distance%10)+tr(" кл.",distance==10?" tile":" tiles");}
};
struct Geography {
    int cols=0,rows=0;
    std::vector<int> ids,difficulty;
    std::vector<Town> towns;
    struct Cell {int state=0,cost=1;};
    std::vector<Cell> cells;
    int width()const{return 350*cols;}
    int height()const{return 300*rows;}
    bool valid(int x,int y)const{return x>=0 && y>=0 && x<width() && y<height();}
    static Point position(){return {int(world::world_xpos),int(world::world_ypos)};}
    static bool driving(){return world::getInt(FO_VAR_Move_on_Car)!=0;}
    static bool moving(){return world::In_WorldMap!=0;}
    static bool usable(){
        int n=world::wmMaxTileNum,w=world::wmNumHorizontalTiles;
        return n>0 && n<=512 && w>0 && w<=32 && n%w==0 && n/w<=32 &&
            int(world::world_xpos)>=0 && int(world::world_xpos)<w*350 &&
            int(world::world_ypos)>=0 && int(world::world_ypos)<n/w*300;
    }
    void load(){
        cols=world::wmNumHorizontalTiles;
        rows=int(world::wmMaxTileNum)/cols;
        ids.resize(cols*rows,-1);
        difficulty.clear();
        int section=-1;
        gameLines("data\\worldmap.txt",[&](const char* line){
            while(*line==' ' || *line=='\t')++line;
            if(*line==';' || *line=='#')return;
            if(*line=='[') {
                section=-1;
                if(!_strnicmp(line,"[tile ",6))section=std::atoi(line+6);
                return;
            }
            if(!_strnicmp(line,"terrain_types",13)){
                for(auto* p=std::strchr(line,':');p;p=std::strchr(p+1,':'))
                    difficulty.push_back(limit(std::atoi(p+1),1,4));
            }
            if(!_strnicmp(line,"art_idx",7) && section>=0 && section<int(ids.size())) {
                auto* p=std::strchr(line,'=');
                if (p)ids[section]=std::atoi(p+1);
            }
        });
        for(int i=0;i<int(ids.size());++i)if(ids[i]<0 && i<20)ids[i]=339+i;
        cells.resize(cols*rows*42);
        update();
    }
    Cell cell(int x,int y)const{
        if(!valid(x,y))return {};
        return cells[(y/50)*(cols*7)+x/50];
    }
    const Town* find(int id)const{for(auto& t:towns)if(t.id==id)return &t;return nullptr;}
    void update(){
        for(int y=0;y<rows*6;++y)for(int x=0;x<cols*7;++x){
            long* data=nullptr;
            game::wmFindCurSubTileFromPos(50*x+25,50*y+25,&data);
            int known=data?limit(data[6],0,2):0;
            int t=known?data[0]:-1;
            cells[y*cols*7+x]={known,t>=0 && t<int(difficulty.size())?difficulty[t]:1};
        }
        towns.clear();
        auto* table=reinterpret_cast<const CityRecord*>(world::wmAreaInfoList);
        int count=world::getInt(FO_VAR_wmMaxAreaNum);
        if(!table || count<1 || count>512)return;
        for(int i=0;i<count;++i) {
            if(!(game::wmAreaIsKnown(i)&1))continue;
            auto& t=table[i];
            if(t.id!=i || t.size<0 || t.size>2 || t.x<0 || t.y<0 || t.x>width()+44 || t.y>height()+42)continue;
            auto& icon=sprites.get(artBase+336+t.size);
            int x=t.x+icon.width/2-22,y=t.y+icon.height/2-21;
            Str s=msg(8,1500+i);
            if(valid(x,y) && !s.empty())towns.push_back({i,x,y,int(t.size),s});
        }
        std::sort(towns.begin(),towns.end(),[](auto& a,auto& b){return normalized(a.title)<normalized(b.title);});
    }
    Journey forecast(Point goal)const{
        Journey r;
        auto start=position();
        if(!valid(goal.x,goal.y))return r;
        int dx=goal.x-start.x,dy=goal.y-start.y;
        r.distance=int(std::lround(std::hypot(dx,dy)/5.0));
        int pixels=std::max(std::abs(dx),std::abs(dy));
        // The walking routine advances a persistent four-step counter before
        // testing terrain. The same route can cost one tick more when started
        // on a different phase. Read it without advancing the actual clock.
        int phase=limit(world::getInt(0x51DEAC),0,4),effort=0;
        for(int i=0;i<pixels;++i){
            // Match the native line's cross-axis step at the half-pixel.
            auto at=[&](int d){return ((std::abs(d)*i+pixels/2)/pixels)*(d<0?-1:1);};
            auto c=cell(start.x+at(dx),start.y+at(dy));
            if(!c.state)r.unknown=true;
            // Unknown ground stays at the neutral estimate. Never look up
            // undiscovered difficulty or encounter data for a preview.
            do{phase=phase%4+1;++effort;}while(phase<limit(c.cost,1,4));
        }
        bool car=driving(),tach=globalValue(439)!=0,upgrade=globalValue(455)!=0,super=globalValue(456)!=0;
        int speed=car?4+int(tach)+int(upgrade)+3*int(super):1;
        int ticks=(effort+speed-1)/speed;
        int perk=limit(game::perk_level(player(),43),0,3);
        double multiplier=sfall::RefitTravelTime();
        if(!std::isfinite(multiplier) || multiplier<0)multiplier=1;
        r.minutes=int(std::lround(ticks*30.0*std::min(100.0,multiplier)*(1-.25*perk)));
        if(car){
            int cost=super?10:100;
            if(upgrade)cost-=cost/10;
            if(globalValue(453))cost/=2;
            r.gas=cost*ticks;
        }
        return r;
    }
};
} // namespace refit
