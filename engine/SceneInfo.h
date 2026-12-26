// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace refit {
bool validHex(int hex){return unsigned(hex)<40000;}
int floorNo(){return int(world::map_elevation);}
int mapNo(){return int(world::map_number);}
bool inLocation(){
    return player() && validHex(player()->tile) && unsigned(floorNo())<3 &&
        player()->elevation==floorNo() && !world::loadingGame && !(sfall::GetLoopFlags()&sfall::WORLDMAP);
}
bool shown(Obj* p) {
    return p && validHex(p->tile) && p->elevation==floorNo() && !(unsigned(p->flags)&fo::ObjectFlag::Hidden);
}
// The native cursor ignores an opaque roof inside the transparent area
// surrounding the player. Sample in unscaled game coordinates, not the lens.
constexpr DWORD roofCutoutAddress=0x6610AC;
bool behindRoof(int x,int y){
    int floor=floorNo();
    if(unsigned(floor)>=3 || !world::square[floor])return false;
    // The game's roof hit test does not validate its tile at map edges.
    if(unsigned(game::square_num_roof(x,y,floor))>=10000)return false;
    if(!game::square_roof_intersect(x,y,floor))return false;
    auto* hole=reinterpret_cast<Obj*>(world::getInt(roofCutoutAddress));
    return !hole || !game::obj_intersects_with(hole,x,y);
}
bool onScreen(Obj* p) {
    if(!shown(p))return false;
    fo::BoundRect bounds;
    game::obj_bound(p,&bounds);
    if(bounds.offx<0 || bounds.x>=screenW() || bounds.offy<0 || bounds.y>=screenH())return false;
    int x=limit((bounds.x+bounds.offx)/2,0,screenW()-1);
    int y=limit((bounds.y+bounds.offy)/2,0,screenH()-1);
    return !behindRoof(x,y);
}
int sceneryKind(Obj* p) {
    if(!p || p->Type()!=fo::OBJ_TYPE_SCENERY)return -1;
    fo::Proto* def=nullptr;
    return util::GetProto(p->protoId,&def)?int(def->scenery.type):-1;
}
bool exitTile(Obj* p) {
    return p && p->Type()==fo::OBJ_TYPE_MISC && unsigned(int(p->protoId)-0x5000010)<8;
}
template<class F>void tileObjects(int tile,F each) {
    if(!validHex(tile))return;
    for(auto* n=world::objectTable[tile];n;n=n->nextObject)if(shown(n->object))each(n->object);
}
template<class F>void around(int center,int radius,F each) {
    if(!validHex(center))return;
    int x=center%200,y=center/200,dy=radius+radius/2+1;
    for(int row=std::max(0,y-dy);row<=std::min(199,y+dy);++row) {
        for(int col=std::max(0,x-radius);col<=std::min(199,x+radius);++col) {
            int tile=row*200+col;
            if(game::tile_dist(center,tile)<=radius)each(tile);
        }
    }
}
struct Point {int x=0,y=0;};
Point hexPos(int tile) {
    long x=0,y=0;
    if(!validHex(tile) || game::tile_coord(tile,&x,&y)<0)return {-50000,-50000};
    return {x+16,y+8};
}
Point floorPos(int square) {
    long x=0,y=0;
    if(unsigned(square)>=10000 || game::square_coord(square,&x,&y)<0)return {-50000,-50000};
    return {x,y};
}
int groundIndex(int tile) {
    auto p=hexPos(tile);
    if(p.x<-40000)return -1;
    return game::square_num(p.x,p.y,floorNo());
}
Obj* obstruction(Obj* viewer,int target,bool bullet=false) {
    if(!viewer || !validHex(target) || !validHex(viewer->tile) || viewer->tile==target)return nullptr;
    Obj* obj=nullptr;
    auto test=bullet?fo::funcoffs::obj_shoot_blocking_at_:fo::funcoffs::obj_sight_blocking_at_;
    game::make_straight_path_func(viewer,viewer->tile,target,nullptr,(DWORD*)&obj,bullet?32:0,(void*)test);
    return obj;
}
bool lineVisible(Obj* object) {
    if (!onScreen(object) || !inLocation())return false;
    auto* b=obstruction(player(),object->tile);
    return b==nullptr || b==object;
}
bool hasWord(const Str& s,std::initializer_list<const char*> names) {
    for(auto name:names)if(s.find(name)!=Str::npos)return true;
    return false;
}
int safeFontColor(int n) {return limit(n,1,228);}
} // namespace refit
