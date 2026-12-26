// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
// Test-only backend. No game process, window, hooks or synthetic keyboard input.
// Link the real layout, widget, sorting, transfer and drawing code to local fixtures.
#include <stdexcept>
#include <iostream>
namespace preview {
using Byte=unsigned char;
using Obj=fo::GameObject;
using Bytes=std::vector<Byte>;
using Str=std::string;
std::map<int,Bytes> files;
std::map<int,fo::Proto> proto;
std::map<int,Str> title,desc;
std::map<Obj*,Str> names;
std::map<Obj*,std::array<int,40>> stats;
std::map<Obj*,std::array<Obj*,3>> worn;
std::map<Str,int> prefs;
std::map<Obj*,std::vector<Obj::InvenItem>> bags;
std::deque<Obj> objects;
int checks=0,images=0,spriteReads=0;
int font=101;
std::map<Str,std::pair<int,int>> frames;
// List only files produced by this invocation. Never pick up stale overlays
// from earlier runs, old revisions or optional saved-town fixtures.
void writeFrames(const Str& manifest="frames.tsv"){
    std::ofstream out(manifest);
    for(auto& it:frames)out<<it.first<<'\t'<<it.second.first<<'\t'<<it.second.second<<'\n';
    out.close();
    if(!out)throw std::runtime_error("Writing the local preview manifest failed");
}
// Text metrics are test output only, stored with the private renders.
std::ofstream layout;
Str viewport;
bool englishPass=false,latinOnly=false;
void verifyAlphabet(const Str& text){
    if(!latinOnly)return;
    for(Byte c:text)if(c>=192 || c==168 || c==184)
        throw std::runtime_error("Unexpected Cyrillic on English screen: "+text);
}
Str prefsFile;
int clippedText=0;
void measure(const char* issue,const Str& text,int x,int y,int room,int need){
    if(viewport.empty())return;
    ++clippedText;
    layout<<(englishPass?"en-":"")<<viewport<<'\t'<<issue<<'\t'<<x<<','<<y<<'\t'<<room<<'/'<<need<<'\t'<<text<<"\n";
}
DWORD flags=0;
Str path;
void check(bool ok,const Str& msg) {
    if (!ok) throw std::runtime_error(msg);
    ++checks;
}
int u16(const Byte* p) {return p[0]*256+p[1];}
unsigned u32(const Byte* p) {return (unsigned(u16(p))<<16)|u16(p+2);}
bool sprite(int id,int dir,int index,int& w,int& h,Bytes& dst) {
    auto it=files.find(id);
    if (it==files.end()) return false;
    auto& b=it->second;
    if(b.size()<74 || index<0 || index>=u16(&b[8]) || dir<0 || dir>=6) return false;
    size_t offset=62u+u32(&b[34+4*dir]);
    for(int i=0;i<index;i++) {
        if(offset+12>b.size()) return false;
        offset+=12+u32(&b[offset+4]);
    }
    if(offset+12>b.size()) return false;
    int width=u16(&b[offset]),height=u16(&b[offset+2]);
    if(width<=0 || width>4096 || height<=0 || height>4096 || offset+12+width*height>b.size()) return false;
    w=width;h=height;
    dst.assign(b.begin()+offset+12,b.begin()+offset+12+width*height);
    ++spriteReads;
    return true;
}
void read(const Str& file) {
    std::ifstream f(file,std::ios::binary);
    unsigned size=0;
    int id=0;
    while(f.read((char*)&id,4)) {
        f.read((char*)&size,4);
        if (!size || size>32u*1024*1024) throw std::runtime_error("Local art data");
        auto& block=files[id];
        block.resize(size);
        if (!f.read((char*)block.data(),size)) throw std::runtime_error("Truncated preview assets");
    }
    for(int n:{-10,-101,-103,0x6000030}) check(files.count(n)>0,"Required game art "+std::to_string(n));
}
void dump(const Str& file,const Bytes& px,int w,int h) {
    check(w>0 && h>0 && px.size()==size_t(w*h),"Raster shape "+file);
    Str key=(englishPass?"en-":"")+file;
    std::ofstream out(key+".bmp",std::ios::binary);
    int stride=(w+3)&~3;
    BITMAPFILEHEADER fileHdr={0x4d42,DWORD(1078+stride*h),0,0,1078};
    BITMAPINFOHEADER bitmapHdr={40,w,h,1,8,0,DWORD(stride*h),0,0,256,256};
    out.write((char*)&fileHdr,sizeof(fileHdr));out.write((char*)&bitmapHdr,sizeof(bitmapHdr));
    auto& pal=files.at(-10);
    for (int i=0;i<256;i++) {
        for(int n=2;n>=0;n--) out.put(char(std::min(255,pal[3*i+n]*4)));
        out.put(0);
    }
    for(int y=h-1;y>=0;y--) {
        out.write((char*)px.data()+y*w,w);
        for(int j=w;j<stride;++j) out.put(0);
    }
    out.close();
    check(out.good(),"Write bitmap "+file);
    frames[key]={w,h};
    ++images;
}
namespace var {
#define VAR_(name,type) type name{};
#define VARC(name,type) type name{};
#define VARA(name,type,n) type name[n]{};
#define VAR2(name,type,n,m) type name[n][m]{};
#define VAR3(name,type,n,m,k) type name[n][m][k]{};
#define VARD(name,type) type* name=nullptr;
#define VARP(name,type) type* name=nullptr;
#include "FalloutEngine/Variables_def.h"
std::map<DWORD,long> variables={{FO_VAR_wmMaxMapNum,160}};
long getInt(DWORD a) {return variables[a];}
long& setInt(DWORD address){return variables[address];}
}
namespace util {
using namespace fo::util;
const Bytes& current() {return files.at(-font);}
DWORD GetTextHeight() {auto& data=current();return u16(&data[4])+u16(&data[10]);}
int letter(const Bytes& data,int n) {return n==32?u16(&data[8]):u16(&data[12+n*8]);}
DWORD GetTextWidth(const char* text) {
    auto& data=current();int w=0;
    for(auto* p=(const Byte*)text;*p;p++) w+=letter(data,*p)+u16(&data[6]);
    return w;
}
void PrintText(char* text,Byte color,DWORD x,DWORD y,DWORD width,DWORD pitch,Byte* px) {
    auto& data=current();int h=u16(&data[4]),gap=u16(&data[6]);
    DWORD edge=std::min(pitch,x+width);
    for(auto* p=(Byte*)text;*p;p++) {
        int w=letter(data,*p);
        if (*p!=32 && w>0) {
            const Byte* metric=&data[12+*p*8];
            int height=u16(metric+2);
            size_t offset=2060+u32(metric+4);
            if (height>h || height<0 || offset+height*w>data.size()) throw std::runtime_error("AAF bounds");
            for(int dy=0;dy<height;++dy) for(int dx=0;dx<w && x+dx<edge;++dx) {
                Byte a=data[offset+dy*w+dx]; if(a>=3) px[(y+h-height+dy)*pitch+x+dx]=color;
            }
        }
        x+=w+gap;
    }
}
bool GetProto(long id,fo::Proto** out) {
    if (!proto.count(id)) return false;
    *out=&proto[id];return true;
}
Obj* GetItemPtrSlot(Obj* p,fo::InvenType slot) {
    if (p && p==var::inven_dude) return slot==0?var::i_worn:slot==1?var::i_rhand:var::i_lhand;
    return worn[p][int(slot)];
}
fo::Window* GetWindow(long id) {return id>=0 && id<50 && var::window_index[id]<var::num_windows?var::window[var::window_index[id]]:nullptr;}
}
namespace func {
using namespace fo::func;
long text_curr(){return font;}
long text_font(long requested){font=requested;return 0;}
const char* proto_get_msg_info(long id,long n){return (n?desc:title)[id].c_str();}
const char* critter_name(Obj* p){return names[p].c_str();}
long item_get_type(Obj* it){return proto[it->protoId].item.type;}
long item_weight(Obj* it){return proto[it->protoId].item.weight;}
long item_cost(Obj* it){
    auto& def=proto[it->protoId].item;
    return def.type==4 && def.ammo.packSize>0?def.cost*it->item.charges/def.ammo.packSize:def.cost;
}
long item_w_max_ammo(Obj* it){return proto[it->protoId].item.weapon.maxAmmo;}
long stat_level(Obj* who,long n){return stats[who][n];}
int whichHand=1;
long intface_is_item_right_hand(){return whichHand;}
long item_total_weight(Obj* p) {
    long w=0;
    for(int i=0;i<p->invenSize;++i) w+=item_weight(p->invenTable[i].object)*p->invenTable[i].count;
    for(auto* it:worn[p]) if(it) w+=item_weight(it);
    return w;
}
long item_total_cost(Obj* p){
    long v=0;
    for(int i=0;i<p->invenSize;++i) {
        auto& s=p->invenTable[i];
        v+=item_cost(s.object)+(s.count-1)*proto[s.object->protoId].item.cost;
    }
    return v;
}
long item_caps_total(Obj* p) {
    int n=0;
    for(int i=0;i<p->invenSize;i++) if(p->invenTable[i].object->protoId==41) n+=p->invenTable[i].count;
    return n;
}
int priceNumerator=2,priceDenominator=1,priceCalls=0;
long barter_compute_value(Obj*,Obj*) {
    ++priceCalls;
    long cash=item_caps_total(var::btable);
    return (item_total_cost(var::btable)-cash)*priceNumerator/priceDenominator+cash;
}
long art_id(long kind,long n,long anim,long weapon,long){return (kind<<24)|(anim<<16)|(weapon<<12)|n;}
}
}
namespace sfall {
long GetGlobalVar(const char* name){return preview::prefs[name];}
long SetGlobalVar(const char* name,int value){return preview::prefs[name]=value;}
DWORD GetLoopFlags(){return preview::flags;}
}

#include "GameItems.h"
#include "GameDataMock.h"
#include "SceneMock.h"
#include "RecordMock.h"
#include "WorldMock.h"
#include "SaveMock.h"
#include "ArmsMock.h"
#include "TurnMock.h"
#include "CrewMock.h"
#include "CameraMock.h"
#include "WorldActionsMock.h"
