// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// Every pixel index belongs to Fallout's palette. Keep the source frame, the
// virtual canvas and the engine surface separate so mouse and art scale together.
namespace refit {
using Byte = unsigned char;
using Str = std::string;
using Obj = fo::GameObject;
#ifdef REFIT_PREVIEW
namespace game = preview::func;
namespace world = preview::var;
namespace util = preview::util;
#else
namespace game = fo::func;
namespace world = fo::var;
namespace util = fo::util;
#endif

constexpr Byte black=228, ink=207, ash=12, brass=59, cream=221, sand=222,
               green=215, soft=196, olive=71, faint=87, amber=144, red=130;
constexpr int artBase = 6 << 24;

int screenW() { return world::scr_size.offx + 1; }
int screenH() { return world::scr_size.offy + 1; }
int limit(int a,int lo,int hi) { return std::max(lo,std::min(a,hi)); }
Str num(int n) { return std::to_string(n); }
Str signedNum(int n) { return (n > 0 ? "+" : "") + num(n); }
Str label(const char* text) { return text && *text && std::strcmp(text,"Error") ? text : ""; }
Str upper(Str text) {
    for (char &ch:text) {
        Byte c=Byte(ch);
        if ((c>='a' && c<='z') || c>=224) ch=char(c-32);
        if (c==184) ch=char(168);
    }
    return text;
}
Str normalized(const Str& text) {
    Str ret;
    for (char c:upper(text)) {
        if (Byte(c)<=32 || Byte(c)==160) continue;
        ret.push_back(Byte(c)==168 ? char(197) : c);
    }
    return ret;
}
// Search only. Keep punctuation intact in names, messages and comparisons.
// Equivalent ammunition labels include 10-мм, 10 мм, 10мм and 10mm.
Str searchKey(const Str& input){
    auto s=normalized(input);
    Str key;key.reserve(s.size());
    auto digit=[](char c){return c>='0' && c<='9';};
    for(size_t i=0;i<s.size();++i){
        char c=s[i];
        if(c=='-' || Byte(c)==150 || Byte(c)==151 || Byte(c)==173)continue;
        if(!key.empty() && digit(key.back()) && i+1<s.size()){
            if((c=='M' || Byte(c)==204) && (s[i+1]=='M' || Byte(s[i+1])==204)){
                key+="MM";++i;continue;
            }
            if(c==',' && digit(s[i+1]))c='.';
        }
        key+=c;
    }
    return key;
}
struct Rect {
    int x=0,y=0,w=0,h=0;
    int right() const {return x+w;}
    int bottom() const {return y+h;}
    int cx() const {return x+w/2;}
    int cy() const {return y+h/2;}
    Rect inner(int pad) const {return {x+pad,y+pad,w-pad*2,h-pad*2};}
    bool inside(int px,int py) const {return px>=x && py>=y && px<right() && py<bottom();}
};

struct Frame {
    int width=0,height=0;
    std::vector<Byte> data;
    void read(int fid,int dir=0,int frame=0) {
        if (fid<0 || dir<0 || dir>=6) return;
#ifdef REFIT_PREVIEW
        preview::sprite(fid,dir,frame,width,height,data);
#else
        util::ArtCacheLock lock;
        auto* a=game::art_ptr_lock(fid,&lock.entryPtr);
        if (!a || frame<0 || frame>=a->numFrames) return;
        long w=0,h=0;
        if (game::art_frame_width_length(a,frame,dir,&w,&h)!=0 || w<=0 || h<=0 || w>4096 || h>4096) return;
        auto* pixels=game::art_frame_data(a,frame,dir);
        if (!pixels) return;
        width=w; height=h;
        data.assign(pixels,pixels+w*h);
#endif
    }
};

// Never retain engine cache pointers across redraws. Keep local copies only
// for visible sprites. The original FRMs are never exported with the mod.
class ArtCache {
    std::map<unsigned long long,Frame> frames;
public:
    const Frame& get(int fid,int dir=0,int frame=0) {
        auto id=unsigned(fid) | (static_cast<unsigned long long>(dir)<<32) |
                (static_cast<unsigned long long>(frame)<<40);
        auto it=frames.try_emplace(id);
        if (it.second) it.first->second.read(fid,dir,frame);
        return it.first->second;
    }
    void clear() {frames.clear();}
    void prune() { if (frames.size()>200) clear(); }
};
ArtCache sprites;
// The Russian RP font maps 0xB8 to punctuation, and 103 has no Yo glyph.
Str displayText(Str s) {
    for(char& c:s) {
        if(Byte(c)==184)c=char(229);
        else if(Byte(c)==168)c=char(197);
        else if(Byte(c)==160)c=' ';
        else if(Byte(c)==150 || Byte(c)==151)c='-';
        else if(Byte(c)==171 || Byte(c)==187)c='"';
        else if(Byte(c)==133)c='.';
        else if(Byte(c)<32)c=' ';
    }
    return s;
}
int textPercent=100;
struct TextSize {
    int old;
    explicit TextSize(int value):old(textPercent) {textPercent=value;}
    ~TextSize(){textPercent=old;}
};
struct Font {
    int old;
    explicit Font(int requested=101):old(game::text_curr()) {
        if (old!=requested) game::text_font(requested);
    }
    ~Font() { if (old!=game::text_curr()) game::text_font(old); }
};
int rawWidth(const Str& s) {return int(util::GetTextWidth(s.c_str()));}
int widthOf(const Str& s) {return (rawWidth(displayText(s))*textPercent+50)/100;}
int fontHeight() {return (int(util::GetTextHeight())*textPercent+50)/100;}
Str ellipsis(const Str& s,int width) {
    if (widthOf(s)<=width) return s;
    const int gap=widthOf("...");
    if (width<=gap) return {};
    size_t end=0, top=s.size();
    while (end<top) {
        size_t mid=(top+end+1)/2;
        if (widthOf(s.substr(0,mid))+gap>width) top=mid-1;
        else end=mid;
    }
    return s.substr(0,end)+"...";
}
std::vector<Str> wrap(const Str& text,int width) {
    std::vector<Str> lines;
    Str word,row;
    auto flush=[&] {
        if (word.empty()) return;
        Str both=row.empty()?word:row+" "+word;
        if (widthOf(both)>width && !row.empty()) {
            lines.push_back(row);
            row=word;
        } else row=both;
        while(row.size()>1 && widthOf(row)>width) {
            size_t n=1;
            while(n+1<row.size() && widthOf(row.substr(0,n+1))<=width) ++n;
            lines.push_back(row.substr(0,n));row.erase(0,n);
        }
        word.clear();
    };
    for (char c:text) {
        if (Byte(c)<=32) {
            flush();
            if (c=='\n') {lines.push_back(row);row.clear();}
        } else word+=c;
    }
    flush();
    if (!row.empty()) lines.push_back(row);
    return lines;
}

struct Canvas {
    int w=0,h=0;
    std::vector<Byte> px;
    void reset(int width,int height,Byte index=black) {
        w=width; h=height; px.assign(w*h,index);
    }
    void pixel(int x,int y,Byte color) {
        if (unsigned(x)<unsigned(w) && unsigned(y)<unsigned(h)) px[y*w+x]=color;
    }
    void fill(Rect r,Byte color) {
        int x1=std::max(r.x,0), x2=std::min(r.right(),w);
        if(x2<=x1) return;
        for (int y=std::max(r.y,0);y<std::min(r.bottom(),h);++y)
            std::memset(px.data()+y*w+x1,color,x2-x1);
    }
    void rim(Rect r,Byte light,Byte dark) {
        fill({r.x,r.y,r.w,1},light);
        fill({r.x,r.y,1,r.h},light);
        fill({r.x,r.bottom()-1,r.w,1},dark);
        fill({r.right()-1,r.y,1,r.h},dark);
    }
    void line(int x,int y,int endX,int endY,Byte color,bool dotted=false) {
        int dx=std::abs(endX-x),dy=-std::abs(endY-y), sx=x<endX?1:-1, sy=y<endY?1:-1;
        int err=dx+dy,i=0;
        for (;;) {
            if (!dotted || (i++%4)<2) pixel(x,y,color);
            if (x==endX && y==endY) break;
            int v=2*err;
            if(v>=dy){err+=dy;x+=sx;}
            if(v<=dx){err+=dx;y+=sy;}
        }
    }
    void patch(const Frame& f,Rect src,Rect dst,bool mask=false,bool repeat=false) {
        if (src.x<0 || src.y<0 || src.w<=0 || src.h<=0 || dst.w<=0 || dst.h<=0 ||
            src.right()>f.width || src.bottom()>f.height) return;
        for (int y=std::max(dst.y,0);y<std::min(dst.bottom(),h);++y) {
            int v=src.y+(repeat?(y-dst.y)%src.h:(y-dst.y)*src.h/dst.h);
            auto* row=f.data.data()+v*f.width+src.x;
            for (int x=std::max(dst.x,0);x<std::min(dst.right(),w);++x) {
                auto c=row[repeat?(x-dst.x)%src.w:(x-dst.x)*src.w/dst.w];
                if (c || !mask) px[y*w+x]=c;
            }
        }
    }
    void part(int id,Rect src,Rect dst,bool mask=false,bool repeat=false) {
        patch(sprites.get(artBase+id),src,dst,mask,repeat);
    }
    void decal(int id,int x,int y) {
        const Frame& f=sprites.get(artBase+id);
        patch(f,{0,0,f.width,f.height},{x,y,f.width,f.height},true);
    }
    void fit(int fid,Rect area,int scale100=100,int dir=0,int frame=0) {
        if (fid<=0 || area.w<1 || area.h<1) return;
        auto& f=sprites.get(fid,dir,frame);
        if (!f.width || !f.height) return;
        int scale=std::min({area.w*1000/f.width,area.h*1000/f.height,scale100*10});
        int fw=std::max(1,f.width*scale/1000), fh=std::max(1,f.height*scale/1000);
        patch(f,{0,0,f.width,f.height},{area.cx()-fw/2,area.cy()-fh/2,fw,fh},true);
    }
    void tint(Rect r,const std::array<Byte,256>& lut) {
        for(int y=std::max(0,r.y);y<std::min(h,r.bottom());++y)
            for(int x=std::max(0,r.x);x<std::min(w,r.right());++x)
                px[y*w+x]=lut[px[y*w+x]];
    }
    void dim(Rect r) {
        // The order of Fallout's palette is not monotonic. Going forward by
        // two indices could turn shadow into bright yellow or animated pixels.
        static auto tones=[] {
            std::array<Byte,256> lut{};
            for (int i=1;i<256;++i) {
                auto from=world::cmap[i];
                int best=INT_MAX;
                for(int k=1;k<=228;++k) {
                    auto rgb=world::cmap[k];
                    int dr=from.R*5-rgb.R*9,dg=from.G*5-rgb.G*9,db=from.B*5-rgb.B*9;
                    int distance=3*dr*dr+5*dg*dg+2*db*db;
                    if(distance<best){best=distance;lut[i]=Byte(k);}
                }
            }
            return lut;
        }();
        tint(r,tones);
    }
    void blit(const Canvas& src,Rect origin,int x,int y) {
        int left=std::max({0,-origin.x,-x}),right=std::min({src.w-origin.x,origin.w,w-x});
        if (left>=right) return;
        for (int sy=std::max({0,-y,-origin.y});sy<std::min({src.h-origin.y,origin.h,h-y});++sy)
            std::memcpy(px.data()+(y+sy)*w+x+left,src.px.data()+(origin.y+sy)*src.w+origin.x+left,right-left);
    }
    void copy(const Canvas& src,int x,int y,bool mask=false) {
        for(int sy=std::max(0,-y);sy<std::min(src.h,h-y);++sy) {
            int left=std::max(0,-x), right=std::min(src.w,w-x);
            if (left>=right) continue;
            const Byte* from=src.px.data()+sy*src.w+left;
            Byte* to=px.data()+(y+sy)*w+x+left;
            if (!mask) std::memcpy(to,from,right-left);
            else for (int i=0;i<right-left;i++) if (from[i])to[i]=from[i];
        }
    }
    // Metal plates have a lit edge and a shaded edge. Joining the two with
    // a modulo repeat creates a vertical stripe. Fold the interior through
    // an odd number of passes so both ends meet their own border texels.
    static int metalSample(int pixel,int span,int original,int edge){
        if(pixel<edge)return pixel;
        if(pixel>=span-edge)return original-(span-pixel);
        int len=span-2*edge,run=original-2*edge-1;
        if(len<2 || run<1)return edge;
        int passes=std::max(1,(len-1)/run);
        if(passes%2==0)--passes;
        int index=((pixel-edge)*passes*run+(len-1)/2)/(len-1);
        int folded=index%(run*2);
        return edge+(folded>run?run*2-folded:folded);
    }
    void pressedMetal(int id,Rect src,Rect dst,int ew,int eh){
        const auto& f=sprites.get(artBase+id);
        if(src.x<0 || src.y<0 || src.right()>f.width || src.bottom()>f.height)return;
        int x0=std::max(0,-dst.x),x1=std::min(dst.w,w-dst.x);
        int y0=std::max(0,-dst.y),y1=std::min(dst.h,h-dst.y);
        if(x1<=x0 || y1<=y0)return;
        std::array<int,2048> column;
        for(int x=x0;x<x1;++x)column[x]=src.x+metalSample(x,dst.w,src.w,ew);
        for(int y=y0;y<y1;++y){
            int v=src.y+metalSample(y,dst.h,src.h,eh);
            const auto* row=f.data.data()+f.width*v;
            auto* out=px.data()+(dst.y+y)*w+(dst.x+x0);
            for(int x=x0;x<x1;++x)*out++=row[column[x]];
        }
    }
    // Nine sections keep screws and radii at their original pixel size.
    // Centre and edges are tiled for metal and stretched for tube glass.
    void panel(int id,Rect src,Rect dst,int lr,int tb,bool metal=true,bool mask=false) {
        int ew=std::min({lr,src.w/2-1,dst.w/2}),eh=std::min({tb,src.h/2-1,dst.h/2});
        if(metal && !mask && dst.w>0 && dst.h>0 && dst.w<=2048 && dst.h<=4096 &&
           (id==220 || id==221 || id==222 || id==238 || id==240)){
            pressedMetal(id,src,dst,ew,eh);
            return;
        }
        int u[]={src.x,src.x+ew,src.right()-ew,src.right()};
        int v[]={src.y,src.y+eh,src.bottom()-eh,src.bottom()};
        int x[]={dst.x,dst.x+ew,dst.right()-ew,dst.right()};
        int y[]={dst.y,dst.y+eh,dst.bottom()-eh,dst.bottom()};
        for (int iy=0;iy<3;++iy) for(int ix=0;ix<3;++ix) {
            part(id,{u[ix],v[iy],u[ix+1]-u[ix],v[iy+1]-v[iy]},
                  {x[ix],y[iy],x[ix+1]-x[ix],y[iy+1]-y[iy]},mask,metal);
        }
    }
    void body(Rect r) {
        panel(220,{0,0,164,217},r,16,20);
        part(48,{0,0,499,23},{r.x,r.y,r.w,23},true);
        part(114,{0,354,537,22},{r.x,r.bottom()-22,r.w,22},true);
        part(48,{0,27,23,300},{r.x,r.y+22,23,r.h-44});
        part(48,{473,28,26,289},{r.right()-26,r.y+22,26,r.h-44});
    }
    void metal(Rect r) {panel(240,{6,119,191,77},r,18,15);}
    void plate(Rect r) {panel(238,{20,53,120,27},r,12,9);}
    void glass(Rect r) {
        panel(48,{278,27,186,222},r,23,19,false);
        // Keep the reflections in the curved glass, darken the tube for green text.
        static auto dark=[] {
            std::array<Byte,256> t{};
            for(int i=0;i<256;i++) t[i]=Byte(i);
            t[12]=14;t[13]=15;t[14]=202;t[15]=207;t[202]=207;t[208]=15;
            return t;
        }();
        tint(r.inner(11),dark);
    }
    void socket(Rect r) {panel(48,{146,175,108,80},r,14,13);}
    void slit(Rect r) {panel(214,{0,0,111,20},r,6,4);}
    void screw(int x,int y) {part(48,{24,21,14,14},{x,y,14,14},true);}
    void emblem(int x,int y) {
        const auto& f=sprites.get(artBase+114);
        if(f.width<150 || f.height<350)return;
        // The badge is cast into an opaque metal sheet. Follow its ring and
        // three pairs of ribs so no rectangle of a different patina survives.
        for(int v=0;v<53;++v)for(int u=0;u<127;++u){
            int dx=u-65,dy=v-26;
            bool ring=dx*dx+dy*dy<=25*25;
            bool rib=(v>=11 && v<20 && u>=25 && u<108) ||
                     (v>=22 && v<32 && u>=2 && u<127) ||
                     (v>=34 && v<43 && u>=20 && u<107);
            if(ring || rib)pixel(x+u,y+v,f.data[(296+v)*f.width+22+u]);
        }
    }
    void warning(Rect r) {
        part(99,{24,155,37,21},r,false,true);
        rim(r,black,76);
    }
    void text(Rect r,const Str& s,Byte c,int align=0,bool shadow=false) {
#ifdef REFIT_PREVIEW
        preview::verifyAlphabet(s);
        if(!s.empty() && (r.x<0 || r.w<1 || r.right()>w || r.y<0 || r.bottom()>h))
            preview::measure("bounds",s,r.x,r.y,r.w,widthOf(s));
#endif
        if (s.empty() || r.x<0 || r.w<1 || r.right()>w) return;
        int available=std::min(textPercent,r.h>0?std::max(100,r.h*100/int(std::max<DWORD>(1,util::GetTextHeight()))):100);
        // Keep the full label on a fixed metal key or a short display.
        // Match the requested type size whenever it fits, then step down
        // only as far as the same original bitmap face at its native size.
        if(available>100){
            int natural=rawWidth(displayText(s));
            if(natural<=r.w && (natural*available+50)/100>r.w)
                available=(natural*125+50)/100<=r.w?125:(natural*110+50)/100<=r.w?110:100;
        }
        TextSize fit(available);
#ifdef REFIT_PREVIEW
        if(!preview::viewport.empty() && widthOf(s)>r.w)preview::measure("short",s,r.x,r.y,r.w,widthOf(s));
#endif
        Str out=displayText(ellipsis(s,r.w));
        if (out.empty()) return;
        int th=fontHeight();
        int y=r.y+std::max(0,(r.h-th)/2), x=r.x;
        if (align) x+=std::max(0,(r.w-widthOf(out))/(align==1?2:1));
        if (y<0 || y+th+1>h || x>=w) return;
        auto stamp=[&](int offset,Byte color){
            int room=std::min(r.right()-x,w-x-offset);
            if(room<1) return;
            if(textPercent==100) {
                util::PrintText(&out[0],color,x+offset,y+offset,room,w,px.data());
                return;
            }
            // Stamp the actual AAF glyphs, then enlarge pixels with nearest-neighbour sampling.
            int sw=rawWidth(out),sh=int(util::GetTextHeight());
            int dw=std::min(room,widthOf(out));
            if(sw<=0 || sh<=0 || dw<=0) return;
            static std::vector<Byte> mask;
            mask.assign((sw+2)*(sh+2),0);
            util::PrintText(&out[0],color,0,0,sw,sw+2,mask.data());
            for(int v=0;v<th;++v) {
                auto* from=mask.data()+(v*sh/th)*(sw+2);
                auto* to=px.data()+(y+v+offset)*w+x+offset;
                for (int u=0;u<dw;++u) {
                    Byte a=from[u*sw/dw];
                    if(a) to[u]=a;
                }
            }
        };
        if (shadow) stamp(1,black);
        stamp(0,c);
    }
    void paragraph(Rect r,const Str& str,Byte c,int skip=0,int step=0) {
        if (r.w<1 || r.h<1) return;
        auto lines=wrap(str,r.w);
        if (!step) step=fontHeight()+2;
        for (int i=std::max(0,skip);i<int(lines.size()) && (i-skip+1)*step<=r.h;++i)
            text({r.x,r.y+(i-skip)*step,r.w,step},lines[i],c);
    }
    void scaleTo(Byte* buffer,int dw,int dh) const {
        if (!buffer || w<1 || h<1 || dw<1 || dh<1) return;
        if (dw==w && dh==h) { std::memcpy(buffer,px.data(),w*h); return; }
        for (int y=0;y<dh;++y) {
            int sy=y*h/dh;
            if (y && sy==(y-1)*h/dh) { std::memcpy(buffer+y*dw,buffer+(y-1)*dw,dw); continue; }
            const Byte* src=px.data()+sy*w;
            for (int x=0;x<dw;++x) buffer[y*dw+x]=src[x*w/dw];
        }
    }
};
} // namespace refit
