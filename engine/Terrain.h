// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace refit {
// Project actual floor, wall and scenery FRMs into the same coordinate system
// as the game's hex grid. There is no camera warp and no map-wide screenshot.
struct MapPatch {int x=0,y=0,w=0,h=0,fid=0,dir=0,frame=0;bool wall=false;};
struct MapScene {
    std::vector<MapPatch> floors,objects;
    std::vector<LocationTag> labels;
    std::vector<int> contacts;
    Point origin;
    int anchor=-1,level=-1;
    int zoom=3,dx=0,dy=0,fitScale=0;
    bool fitted=false;
    int index=0,marker=-1;
    bool details=true,sensor=false,ready=false;
    int scale()const{
        static constexpr int values[]={10,15,22,32,45,60,80,100};
        return fitScale?fitScale:values[limit(zoom,0,7)];
    }
    // An exit strip can consist of dozens of adjacent grid objects. Collapse
    // connected, discovered tiles into one real middle tile per strip. Never
    // look through the fog or use the hidden destination to label an exit.
    void nameLandmarks(std::vector<int> exits,std::unordered_map<int,int> footprint={}) {
        labels.clear();
        for(const auto& t:survey.places) {
            if(t.kind==Exit)exits.push_back(t.tile);
            else labels.push_back({t.tile,t.kind,placeTypes[t.kind]});
        }
        std::sort(exits.begin(),exits.end());
        exits.erase(std::unique(exits.begin(),exits.end()),exits.end());
        std::unordered_set<int> known(exits.begin(),exits.end());
        for(int t:exits)footprint.emplace(t,0);
        std::vector<int> strip;
        for(int from:exits) {
            auto root=footprint.find(from);
            if(root==footprint.end())continue;
            int destination=root->second;
            footprint.erase(root);
            strip.clear();strip.push_back(from);
            for(size_t i=0;i<strip.size();i++)
                around(strip[i],5,[&](int t){
                    // Repeated signs can sit several cells back from a strip.
                    // A different nonzero route always stays separate.
                    auto cell=footprint.find(t);
                    if(cell==footprint.end())return;
                    int route=cell->second;
                    if(route && destination && route!=destination)return;
                    if(!destination)destination=route;
                    footprint.erase(cell);strip.push_back(t);
                });
            // A gap in known ground doesn't imply two separate exits. Use the
            // physical grid only for connectivity. Position and extent of each
            // label come exclusively from tiles already seen by the character.
            strip.erase(std::remove_if(strip.begin(),strip.end(),[&](int t){return !known.count(t);}),strip.end());
            long long sx=0,sy=0;
            for(int t:strip){Point p=hexPos(t);sx+=p.x;sy+=p.y;}
            int cx=int(sx/int(strip.size())),cy=int(sy/int(strip.size()));
            int tile=from;long long best=-1;
            for(int t:strip) {
                Point p=hexPos(t);
                long long x=p.x-cx,y=p.y-cy,d=x*x+y*y;
                if(best<0 || d<best){tile=t;best=d;}
            }
            Point center=hexPos(20100);
            int x=cx-center.x,y=cy-center.y;
            Str caption=std::abs(x)>std::abs(y)*2?
                (x<0?tr("Переход слева","Left exit"):tr("Переход справа","Right exit")):
                (y<0?tr("Переход сверху","Upper exit"):tr("Переход снизу","Lower exit"));
            labels.push_back({tile,Exit,caption});
        }
        std::stable_sort(labels.begin(),labels.end(),[](const auto& a,const auto& b){
            if(a.kind!=b.kind)return a.kind<b.kind;
            auto x=hexPos(a.tile),y=hexPos(b.tile);
            return x.x==y.x?x.y<y.y:x.x<y.x;
        });
        std::array<int,CountKinds> counts{},ranks{};
        for(const auto& t:labels)counts[t.kind]++;
        for(auto& t:labels)if(counts[t.kind]>1)t.ordinal=++ranks[t.kind];
    }
    void build(bool scan) {
        ready=false;
        labels.clear();marker=-1;
        std::vector<int> exits;
        std::unordered_map<int,int> footprint;
        if(!inLocation() || !world::square[floorNo()])return;
        survey.visit(true);floors.clear();objects.clear();contacts.clear();
        level=survey.floor;anchor=player()->tile;
        origin=hexPos(anchor);sensor=scan;
        auto* sq=world::square[floorNo()];
        for(int i=0;i<10000;i++) if(survey.known(i)) {
            int id=int(sq[i]&0xfff);
            if(id<2)continue;
            Point pos=floorPos(i);
            floors.push_back({pos.x,pos.y,80,36,(4<<24)|id});
        }
        for(int tile=0;tile<40000;++tile) {
            if(!world::objectTable[tile])continue;
            bool explored=survey.known(groundIndex(tile));
            tileObjects(tile,[&](Obj* o) {
                int type=o->Type();
                if (type==fo::OBJ_TYPE_CRITTER) {
                    if(scan && !o->critter.IsDead() && !isMember(o)) contacts.push_back(tile);
                    return;
                }
                bool seen=(o->flags&fo::ObjectFlag::Seen)!=0;
                if(exitTile(o)){
                    if(landmark(o)!=Exit)return;
                    // sfall 4.5.2 omits the misc exit view of this union. Its
                    // first word after the object state is the map number.
                    static_assert(offsetof(Obj,item.charges)==0x3c,"1.02d exit layout");
                    footprint.emplace(tile,o->item.charges);
                    if(seen || (explored && game::tile_dist(anchor,tile)<=10 && lineVisible(o)))exits.push_back(tile);
                    return;
                }
                if(!explored)return;
                bool nearby=game::tile_dist(anchor,tile)<=10 && lineVisible(o);
                if(!seen && !nearby)return;
                if (type!=fo::OBJ_TYPE_WALL && type!=fo::OBJ_TYPE_SCENERY && o->protoId!=455)return;
                int kind=landmark(o);
                if(kind>=Stair && (nearby || (seen && kind!=Car)))survey.add(tile,kind);
                if(kind>=0 && kind<=Building && nearby)survey.track(kind,tile);
                if (o->artFid<=0 || (o->flags&fo::ObjectFlag::NoHighlight && !seen))return;
                fo::BoundRect b;game::obj_bound(o,&b);
                int w=b.offx-b.x+1,h=b.offy-b.y+1;
                if(w<=0 || h<=0 || w>2048 || h>2048)return;
                objects.push_back({b.x,b.y,w,h,o->artFid,limit(o->rotation,0,5),std::max<long>(0,o->frm),type==fo::OBJ_TYPE_WALL});
            });
        }
        std::stable_sort(objects.begin(),objects.end(),[](auto& a,auto& b){return a.y+a.h<b.y+b.h;});
        nameLandmarks(std::move(exits),std::move(footprint));
        ready=true;
    }
    void fit(int w,int h) {
        int loX=origin.x-32,loY=origin.y-16,hiX=origin.x+32,hiY=origin.y+16;
        auto bound=[&](int x,int y,int width,int height){
            loX=std::min(loX,x);hiX=std::max(hiX,x+width);
            loY=std::min(loY,y);hiY=std::max(hiY,y+height);
        };
        for(const auto& t:floors)bound(t.x,t.y,t.w,t.h);
        for(const auto& t:objects)bound(t.x,t.y,t.w,t.h);
        for(const auto& t:labels){
            auto p=hexPos(t.tile);
            bound(p.x,p.y,0,0);
        }
        int k=limit(std::min((w-36)*100/(hiX-loX),(h-30)*100/(hiY-loY)),1,100);
        fitScale=0;zoom=7;
        while(zoom>0 && scale()>k)--zoom;
        fitted=true;fitScale=k;marker=-1;
        dx=(origin.x-(loX+hiX)/2)*k/100;
        dy=(origin.y-(loY+hiY)/2)*k/100;
    }
    // Palette ramps in the installed game are not continuous RGB intensities.
    // Convert by luminance and keep the original grain in the phosphor.
    static Byte pixel(Byte color,int layer,int x,int y) {
        auto& rgb=world::cmap[color];
        int value=(int(rgb.R)*3+int(rgb.G)*6+int(rgb.B))/10;
        int dither=((x&1)*2+(y&1))*2;
        int b=limit((value+dither+2)/6,0,9);
        static constexpr Byte ramp[3][10]={
            {98,95,94,93,92,74,73,72,71,70},
            {94,92,74,73,72,71,70,69,69,69},
            {92,73,72,71,70,69,196,215,215,215}};
        return ramp[layer][b];
    }
    Point project(Point p,const Canvas& c,int k)const {
        return {c.w/2+dx+(p.x-origin.x)*k/100,c.h/2+dy+(p.y-origin.y)*k/100};
    }
    void sprite(Canvas& image,const MapPatch& m,int layer,int k)const {
        Point p=project({m.x,m.y},image,k);
        int x2=p.x+(m.w*k+99)/100, y2=p.y+(m.h*k+99)/100;
        if(p.x>=image.w || p.y>=image.h || x2<=0 || y2<=0)return;
        auto& f=sprites.get(m.fid,m.dir,m.frame);
        if (f.data.empty())return;
        for(int y=std::max(0,p.y);y<std::min(y2,image.h);++y) {
            auto* line=f.data.data()+(y-p.y)*f.height/(y2-p.y)*f.width;
            for(int x=std::max(p.x,0);x<std::min(image.w,x2);++x) {
                auto v=line[(x-p.x)*f.width/(x2-p.x)];
                if(v)image.px[y*image.w+x]=pixel(v,layer,x,y);
            }
        }
    }
    Rect badge(int i,int w,int h)const{
        auto p=hexPos(labels[i].tile);
        int x=w/2+dx+(p.x-origin.x)*scale()/100;
        int y=h/2+dy+(p.y-origin.y)*scale()/100;
        int half=labels[i].ordinal>9?15:labels[i].ordinal?12:9;
        if(x<=half || y<11 || x>=w-half-1 || y>=h-11)return {};
        return {x-half,y-9,2*half+1,18};
    }
    int hit(Point mouse,const Rect& view)const{
        for(int i=int(labels.size())-1;i>=0;--i)
            if(badge(i,view.w,view.h).inside(mouse.x-view.x,mouse.y-view.y))return i;
        return -1;
    }
    void center(int n=-1) {
        fitted=false;
        marker=n;
        dx=dy=0;
        if(unsigned(n)<labels.size()) {
            auto p=hexPos(labels[n].tile);
            dx=(origin.x-p.x)*scale()/100;
            dy=(origin.y-p.y)*scale()/100;
        }
    }
    void enlarge(int amount,Point at={}) {
        int k=scale();
        if(!amount || (amount>0 && k>=100) || (amount<0 && k<=10))return;
        fitted=false;fitScale=0;
        if(k>scale() && amount<0)++amount;
        if(k<scale() && amount>0)--amount;
        zoom=limit(zoom+amount,0,7);
        dx=at.x+(dx-at.x)*scale()/k;
        dy=at.y+(dy-at.y)*scale()/k;
    }
    static void actor(Canvas& c,Point p,bool you){
        if(you) {
            for(int r=0;r<=14;r++){
                int w=(r*2+1)/3+2;
                c.fill({p.x-w,p.y-9+r,w*2+1,2},100);
            }
            c.line(p.x-7,p.y+4,p.x-1,p.y-7,green);
            c.line(p.x,p.y-7,p.x+7,p.y+4,green);
            c.line(p.x-6,p.y+4,p.x+6,p.y+4,green);
            c.fill({p.x-1,p.y-1,3,3},green);
        }else{
            c.fill({p.x-3,p.y-3,7,7},100);
            c.rim({p.x-4,p.y-4,9,9},soft,soft);
            c.fill({p.x-1,p.y-1,3,3},soft);
        }
    }
    void draw(Canvas& dest,Rect r,bool translucent=false) {
        Canvas c;c.reset(r.w,r.h,100);
        if(!ready) {dest.text(r,tr("Карта недоступна","Map unavailable"),olive,1);return;}
        int k=scale();
        if (details)for (const auto& m:floors)sprite(c,m,0,k);
        for (const auto& m:objects)if(details || m.wall)sprite(c,m,m.wall?2:1,k);
        if(translucent) {
            for(int i=0;i<c.h;i++)for(int j=0;j<c.w;j++) {
                auto& v=c.px[i*c.w+j];
                if((v==100 && ((j+i)&1)) || (((i+2*j)&3)==0))v=0;
            }
        }
        Rect inner{11,11,r.w-22,r.h-22};
        for(int i=0;i<int(labels.size());i++) {
            auto& tag=labels[i];
            Rect b=badge(i,c.w,c.h);
            if(!b.w)continue;
            c.fill(b,95);c.rim(b,i==marker?green:72,i==marker?green:73);
            c.text(b,tag.sign(),i==marker?green:69,1);
        }
        for(int tile:contacts) {
            Point p=project(hexPos(tile),c,k);
            if(inner.inside(p.x,p.y)) {
                c.rim({p.x-3,p.y-3,7,7},69,70);c.fill({p.x-1,p.y-1,3,3},69);
            }
        }
        for(auto* m:party()) {
            if(!shown(m))continue;
            auto p=project(hexPos(m->tile),c,k);
            if(!inner.inside(p.x,p.y))continue;
            actor(c,p,m==player());
        }
        dest.copy(c,r.x,r.y);dest.rim(r,90,88);
    }
};
} // namespace refit
