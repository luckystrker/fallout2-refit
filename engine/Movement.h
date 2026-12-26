// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace refit {
struct TileExpense {
    int distance=0,cost=0,move=0,points=0,left=0;
    bool reachable=false,attack=false;
};
TileExpense expense(int steps,int attackCost){
    TileExpense bill;
    bill.distance=steps;
    if(steps<=0 || !player())return bill;
    bill.cost=game::critter_compute_ap_from_distance(player(),steps);
    bill.move=std::min(bill.cost,std::max(0,int(world::combat_free_move)));
    bill.points=bill.cost-bill.move;
    bill.left=ap()-bill.points;
    bill.reachable=bill.cost>=0 && bill.left>=0;
    bill.attack=bill.reachable && attackCost>=0 && bill.left>=attackCost;
    return bill;
}
void hexRim(Canvas& c,Point p,int scale,Byte color,int mask=63){
    int w=16*scale/100,h=8*scale/100;
    Point k[]={{0,-h},{w,-h/2},{w,h/2},{0,h},{-w,h/2},{-w,-h/2},{0,-h}};
    for(int i=0;i<6;++i)if(mask&(1<<i))c.line(p.x+k[i].x,p.y+k[i].y,p.x+k[i+1].x,p.y+k[i+1].y,color);
}
void clearActorSilhouette(Canvas& c,Obj* who){
    Rect box=screenBounds(who);
    auto& f=actorFrame(who);
    if(f.data.empty() || box.w<=0 || box.h<=0 || box.w>1600 || box.h>1600)return;
    for(int y=0;y<box.h;++y)for(int x=0;x<box.w;++x)
        if(f.data[y*f.height/box.h*f.width+x*f.width/box.w])c.pixel(x+box.x,y+box.y,0);
}
struct RangePreview {
    struct Step {int tile,distance;};
    std::vector<Step> reach;
    std::array<Byte,40000> surface{};
    std::vector<int> path;
    int who=-1,start=-1,elevation=-1,budget=0,tile=-1;
    DWORD scanned=0,routed=0;
    void invalidate(){
        who=start=tile=-1;path.clear();reach.clear();scanned=routed=0;
    }
    void walkable(int threshold){
        reach.clear();
        if(threshold<=0 || !validHex(start))return;
        std::array<bool,40000> visited{};
        visited[start]=true;reach.push_back({start,0});
        for(size_t i=0;i<reach.size();++i){
            auto old=reach[i];
            if(old.distance>=threshold)continue;
            for(int dir=0;dir<6;++dir){
                int t=game::tile_num_in_direction(old.tile,dir,1);
                if(!validHex(t) || visited[t])continue;
                visited[t]=true;
                if(game::obj_blocking_at(player(),t,floorNo()))continue;
                reach.push_back({t,old.distance+1});
            }
        }
        scanned=nowMs();
    }
    void plan(int goal){
        path.clear();tile=goal;routed=nowMs();
        if(!validHex(tile) || tile==start || game::obj_blocking_at(player(),tile,floorNo()))return;
        std::array<char,1000> directions{};
        int n=routeLength(player(),goal,directions.data());
        if(n<=0 || n>int(directions.size()))return;
        int at=start;
        for(int i=0;i<n;++i){
            if(unsigned(directions[i])>=6){path.clear();return;}
            at=game::tile_num_in_direction(at,directions[i],1);
            if(!validHex(at)){path.clear();return;}
            path.push_back(at);
        }
        if(at!=tile)path.clear();
    }
    int attackCost()const{
        Arm arm;arm.read(activeHand());
        if(arm.blocked || !arm.isWeapon || (arm.cap && arm.loaded<=0))return -1;
        if(arm.current().mode!=5)return arm.current().cost;
        for(auto& c:arm.modes)if(c.mode!=5)return c.cost;
        return -1;
    }
    bool draw(FieldWindows& p,Dashboard& board,int bottom){
        board.moveCost=board.moveExtra=0;
        bool freeHand=worldInputAllowed() && !game::anim_busy(player()) && !camera.held &&
            p.capture==Dock::None && p.hover==Dock::None && p.y<bottom && !field.pendingRefill && field.ammoMenu<0;
        if(!freeHand || !inFight())return false;
        bool zone=keys.held(Range);
        bool preview=option(Forecast) && world::gmouse_3d_current_mode==0;
        if(!zone && !preview)return false;
        int cost=attackCost(),one=game::critter_compute_ap_from_distance(player(),1);
        int available=limit((ap()+int(world::combat_free_move))/std::max(1,one),0,120);
        if(who!=player()->id || start!=player()->tile || elevation!=floorNo() || budget!=available){
            invalidate();who=player()->id;start=player()->tile;elevation=floorNo();budget=available;
        }
        auto& c=lens.marks;
        int z=lens.transform.zoom;
        bool painted=false;
        if(zone){
            if(!scanned || nowMs()-scanned>=320)walkable(budget);
            surface.fill(0);
            for(auto& cell:reach){
                auto bill=expense(cell.distance,cost);
                if(!cell.distance || bill.reachable)surface[cell.tile]=(!cell.distance || bill.attack)?soft:brass;
            }
            for(auto& cell:reach)if(cell.distance){
                auto point=mapCell(cell.tile);
                Byte color=surface[cell.tile];
                if(!color || point.x<-25 || point.y<-12 || point.x>screenW()+25 || point.y>bottom+12)continue;
                int edges=0;
                for(int d=0;d<6;++d){
                    int other=game::tile_num_in_direction(cell.tile,d,1);
                    if(!validHex(other) || !surface[other] || (color==soft && surface[other]!=color))edges|=1<<d;
                }
                if(edges)hexRim(c,point,z,color,edges);
                c.fill({point.x-1,point.y-1,3,3},ink);
                c.fill({point.x-1,point.y,3,1},color);
                painted=true;
            }
            combatants([&](Obj* who,int){if(seeActor(who))clearActorSilhouette(c,who);});
        }
        if(!preview)return painted;
        int selected=cursorTile(p.x,p.y);
        if(selected!=tile || nowMs()-routed>200)plan(selected);
        if(path.empty())return painted;
        auto bill=expense(int(path.size()),cost);
        board.moveCost=bill.points;board.moveExtra=bill.move;
        if(path.size()>120)return painted;
        for(int j=0;j<int(path.size());++j){
            auto q=mapCell(path[j]);bool end=j+1==int(path.size());
            Byte tone=j+1<=available?(expense(j+1,cost).attack?green:amber):red;
            if(end)hexRim(c,q,z,tone);
            else{
                c.fill({q.x-3,q.y-2,7,5},black);c.fill({q.x-2,q.y-1,5,3},tone);
            }
        }
        Str detail=tr("ОД  ","AP  ")+num(bill.points)+(bill.move?"   +"+num(bill.move)+tr(" шаг."," steps"):"")+
            (bill.reachable?tr("   Ост. ","   Left ")+num(bill.left):tr("   Не хватает ","   Short ")+num(-bill.left));
        TextSize size(std::min(textPercent,125));
        int w=widthOf(detail)+18,h=fontHeight()+10;
        int x=limit(p.x+24,4,screenW()-w-4),y=p.y+23;
        if(y+h>bottom-3)y=p.y-23-h;
        tag(c,{x,y,w,h},detail,bill.reachable?green:amber);
        return true;
    }
};
} // namespace refit
