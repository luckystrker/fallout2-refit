// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace refit {
Str patchRoot() {
#ifdef REFIT_PREVIEW
    return preview::path+"\\data";
#else
    char path[MAX_PATH]{};
    GetPrivateProfileStringA("system","master_patches","data",path,MAX_PATH,".\\fallout2.cfg");
    return path;
#endif
}
unsigned readBig(const Byte* data) {
    return (unsigned(data[0])<<24)|(unsigned(data[1])<<16)|(unsigned(data[2])<<8)|data[3];
}
struct OldMap {
    int map=0,level=0;
    unsigned offset=0;
    Str title;
};
struct Atlas {
    std::vector<OldMap> known;
    std::array<Byte,10000> bits{};
    int active=-1,start=0,capacity=1,zoom=1;
    bool hasMap=false;
    Str file;
    // Standard 4K LZSS ring, with the game file's 18-byte lookahead.
    // Both compressed input and 200 x 200 two-bit output have hard bounds.
    bool unpack(const std::vector<Byte>& bytes) {
        std::array<Byte,4096> window;
        window.fill(32);
        size_t in=0,out=0,write=4096-18;
        auto append=[&](Byte b) {
            window[write++ & 4095]=b;
            bits[out++]=b;
        };
        while (out<bits.size() && in<bytes.size()) {
            Byte flags=bytes[in++];
            for (unsigned bit=1;bit<=128 && out<bits.size();bit<<=1) {
                if (in>=bytes.size()) return false;
                unsigned a=bytes[in++];
                if(flags&bit)append(Byte(a));
                else {
                    if (in>=bytes.size())return false;
                    unsigned b=bytes[in++],source=((b&240)<<4)+a;
                    for(unsigned i=0;i<3+(b&15) && out<bits.size();i++)append(window[(source+i)&4095]);
                }
            }
        }
        return out==bits.size();
    }
    void choose(int n) {
        if (unsigned(n)>=known.size())return;
        active=n;start=limit(start,n-capacity+1,n);hasMap=false;
        std::ifstream in(file,std::ios::binary);
        Byte hdr[5]{};
        if(!in.seekg(known[n].offset) || !in.read((char*)hdr,5))return;
        unsigned length=readBig(hdr);
        if(!length || length>11024 || hdr[4]>1)return;
        std::vector<Byte> block(length);
        if(!in.read((char*)block.data(),length))return;
        if(hdr[4])hasMap=unpack(block);
        else if(length==bits.size()){std::copy(block.begin(),block.end(),bits.begin());hasMap=true;}
    }
    void init() {
        file=patchRoot()+"\\maps\\automap.db";
        known.clear();active=-1;start=0;hasMap=false;
        std::ifstream in(file,std::ios::binary);
        Byte hdr[1925]{};
        if(!in.read((char*)hdr,sizeof hdr) || hdr[0]!=1)return;
        unsigned size=readBig(hdr+1);
        if(size<sizeof hdr || size>64u*1024*1024)return;
        int count=limit(world::getInt(FO_VAR_wmMaxMapNum),0,160);
        for(int i=0;i<count*3;i++) {
            unsigned offset=readBig(hdr+5+4*i);
            if(offset<sizeof hdr || offset>=size-4 || !game::wmMapIdxIsSaveable(i/3))continue;
            long area=-1;
            if(!game::automapDisplayMap(i/3) && game::wmMatchAreaFromMap(i/3,&area)!=0)continue;
            Str name=msg(8,200+i);
            if (name.empty())name=label(game::map_get_short_name(i/3));
            known.push_back({i/3,i%3,offset,name+"   "+num(i%3+1)});
        }
        if(!known.empty()){
            int index=0;
            for(int n=0;n<int(known.size());++n){
                if(known[n].map==world::map_number && known[n].level==world::map_elevation){index=n;break;}
            }
            choose(index);
        }
    }
    int value(int x,int y)const {
        if(!hasMap || unsigned(x)>=200 || unsigned(y)>=200)return 0;
        return (bits[y*50+x/4]>>(6-2*(x&3)))&3;
    }
    void draw(Rect r) {
        auto& c=canvas();
        int left=r.w*35/100;
        c.text({r.x,r.y,left,25},tr("ИЗУЧЕННЫЕ КАРТЫ","VISITED AREAS"),green);
        tubeKey({r.x+left+14,r.y,r.w-left-119,25},{Verb::Display},tr("Текущая локация","Current area"),false,tr("Текстуры пола, выходы и спутники","Floor tiles, exits and party members"));
        tubeKey({r.right()-99,r.y,47,25},{Verb::Minus},"-",false,tr("Уменьшить","Zoom out"),zoom>1);
        tubeKey({r.right()-47,r.y,47,25},{Verb::Plus},"+",false,tr("Увеличить","Zoom in"),zoom<3);
        if(known.empty()) {
            c.paragraph({r.x,r.y+72,r.w,70},tr("В памяти прибора пока нет карт посещенных мест.","No maps of visited areas stored yet."),olive);
            return;
        }
        int step=std::max(29,2*fontHeight()+4);
        capacity=std::max(1,(r.h-80)/step);
        start=limit(start,0,int(known.size())-capacity);
        ui.add({r.x,r.y+35,left,r.h-35},{Verb::Scroll});
        for(int j=0;j<capacity && start+j<int(known.size());++j) {
            int i=start+j;Act a{Verb::Select,i};
            Rect cell{r.x,r.y+36+j*step,left-8,step-1};
            currentRow(cell,i==active,a==ui.over);
            tubeTitle(cell,a,6,known[i].title,i==active?green:soft);
        }
        rail({r.x+left-4,r.y+35,3,capacity*step},start,capacity,int(known.size()));
        pageDirections({r.x,r.bottom()-29,left,27},start,capacity,int(known.size()));
        Rect view{r.x+left+14,r.y+38,r.w-left-14,r.h-45};
        c.rim(view,90,92);ui.add(view,{Verb::Inspect});
        if(!hasMap) {c.text(view,tr("Карта недоступна","Map unavailable"),olive,1);return;}
        int x1=199,x2=0,y1=199,y2=0;
        for(int y=0;y<200;++y)for(int x=0;x<200;++x)if(value(x,y)) {
            x1=std::min(x1,x);x2=std::max(x2,x);y1=std::min(y1,y);y2=std::max(y2,y);
        }
        double k=std::min(double(view.w-25)/std::max(10,x2-x1),double(view.h-25)/std::max(10,y2-y1))*(0.75+0.25*zoom);
        k=std::min(k,7.0);
        for(int y=y1;y<=y2;y++)for(int x=x1;x<=x2;x++)if(auto a=value(x,y)) {
            int dx=view.cx()+int((x-0.5*(x1+x2))*k),dy=view.cy()+int((y-0.5*(y1+y2))*k);
            int s=std::max(1,int(std::ceil(k)));
            if (view.inner(s+1).inside(dx,dy))c.fill({dx,dy,s,std::max(1,s/2)},a==1?green:73);
        }
    }
};
} // namespace refit
