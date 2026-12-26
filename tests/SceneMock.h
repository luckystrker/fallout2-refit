// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace preview {
std::deque<fo::ObjectTable> grid;
int projectionX=0,projectionY=0;
int blockAt=-1;
bool roofOpaque=false,roofHole=false,roofOutside=false;
int roofChecks=0;
Obj* stopper=nullptr;
void locate(Obj* p,int tile,int elevation=0){
    p->tile=tile;p->elevation=elevation;
    grid.push_back({p,var::objectTable[tile]});var::objectTable[tile]=&grid.back();
}
namespace func {
long wmMapIdxIsSaveable(long n) {return n!=79;}
long tile_dist(long a,long b){
    return std::max(std::abs(a%200-b%200),std::abs(a/200-b/200));
}
long tile_coord(long t,long* x,long* y){
    int ex=t%200-100,ey=t/200-100;
    *x=624-24*ex+16*ey-(ex&1)*8;
    *y=352+6*ex+12*ey-(ex&1)*6;
    *x+=projectionX;*y+=projectionY;
    return 0;
}
long square_coord(long idx,long* x,long* y) {
    int ex=idx%100-50,ey=idx/100-50;
    *x=600-48*ex+32*ey;*y=342+12*ex+24*ey;
    return 0;
}
long square_num(long x,long y,long) {
    x-=640;y-=360;
    int a=int(std::round((32*y-24*x)/1536.0));
    int b=int(std::round((12*x+48*y)/1536.0));
    return 5050+a+100*b;
}
long square_num_roof(long x,long y,long el){return roofOutside?-1:square_num(x,y+96,el);}
long square_roof_intersect(long,long,long){++roofChecks;return roofOpaque;}
long obj_intersects_with(Obj*,long,long){return roofHole;}
long make_straight_path_func(Obj*,DWORD,DWORD to,void*,DWORD* out,long,void*) {
    *out=blockAt>=0 && int(to%200)>=blockAt?DWORD(stopper):0;return 0;
}
void obj_bound(Obj* o,fo::BoundRect* r){
    long x=0,y=0;tile_coord(o->tile,&x,&y);
    auto& src=files[o->artFid];
    int w=src.size()<74?36:u16(&src[62]),h=src.size()<74?48:u16(&src[64]);
    if(src.size()>=62) {
        x+=short(u16(&src[10+2*o->rotation]));
        y+=short(u16(&src[22+2*o->rotation]));
    }
    r->x=x+16-w/2;r->y=y+8-h;r->offx=r->x+w-1;r->offy=r->y+h-1;
}
}
}
namespace sfall {
long LoadGameHook::interfaceWID=-1;
}
namespace fo::funcoffs {
const DWORD obj_shoot_blocking_at_=0;
const DWORD obj_sight_blocking_at_=0;
}
