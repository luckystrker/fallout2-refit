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
    int zoom=3,dx=0,dy=0;
    int index=0,marker=-1;
    bool details=true,sensor=false,ready=false;
    int scale()const{
        static constexpr int values[]={10,15,22,32,45,60,80,100};
        return values[limit(zoom,0,7)];
    }
    void build(bool scan) {
        ready=false;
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
                if(!explored)return;
                bool seen=(o->flags&fo::ObjectFlag::Seen)!=0;
                bool nearby=game::tile_dist(anchor,tile)<=10 && lineVisible(o);
                if(!seen && !nearby)return;
                if (type!=fo::OBJ_TYPE_WALL && type!=fo::OBJ_TYPE_SCENERY && !exitTile(o) && o->protoId!=455)return;
                int kind=landmark(o);
                if(kind>=Stair && (nearby || (seen && kind!=Car)))survey.add(tile,kind);
                if(kind>=0 && kind<=Building && nearby)survey.track(kind,tile);
                if (exitTile(o) || o->artFid<=0 || (o->flags&fo::ObjectFlag::NoHighlight && !seen))return;
                fo::BoundRect b;game::obj_bound(o,&b);
                int w=b.offx-b.x+1,h=b.offy-b.y+1;
                if(w<=0 || h<=0 || w>2048 || h>2048)return;
                objects.push_back({b.x,b.y,w,h,o->artFid,limit(o->rotation,0,5),std::max<long>(0,o->frm),type==fo::OBJ_TYPE_WALL});
            });
        }
        std::stable_sort(objects.begin(),objects.end(),[](auto& a,auto& b){return a.y+a.h<b.y+b.h;});
        labels=survey.places;
        std::stable_sort(labels.begin(),labels.end(),[](auto& a,auto& b){return a.kind<b.kind;});
        ready=true;
    }
    void fit(int w,int h) {
        int rx=130,ry=90;
        for(const auto& t:floors) {
            rx=std::max(rx,std::abs(t.x+40-origin.x)+45);
            ry=std::max(ry,std::abs(t.y+18-origin.y)+24);
        }
        int k=std::min((w-24)*50/rx,(h-24)*50/ry);
        zoom=6;
        while(zoom>0 && scale()>k)--zoom;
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
    void center(int n=-1) {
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
        zoom=limit(zoom+amount,0,7);
        dx=at.x+(dx-at.x)*scale()/k;
        dy=at.y+(dy-at.y)*scale()/k;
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
            auto p=project(hexPos(tag.tile),c,k);
            if (!inner.inside(p.x,p.y))continue;
            Rect b{p.x-9,p.y-9,19,18};
            c.fill(b,95);c.rim(b,i==marker?green:72,i==marker?green:73);
            c.text(b,markSigns[tag.kind],i==marker?green:69,1);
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
            if(m==player()) {
                c.fill({p.x-4,p.y-4,9,9},98);
                c.line(p.x-7,p.y+4,p.x-1,p.y-7,green);
                c.line(p.x,p.y-7,p.x+7,p.y+4,green);
                c.line(p.x-6,p.y+4,p.x+6,p.y+4,green);
                c.fill({p.x-1,p.y-1,3,3},215);
            } else {
                c.fill({p.x-3,p.y-3,7,7},100);
                c.rim({p.x-4,p.y-4,9,9},soft,soft);
                c.fill({p.x-1,p.y-1,3,3},soft);
            }
        }
        dest.copy(c,r.x,r.y);dest.rim(r,90,88);
    }
};
} // namespace refit
