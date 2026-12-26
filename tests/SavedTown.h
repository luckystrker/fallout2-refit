// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace scene {
// A display-only fixture: read the elevation-zero square block and recognise
// already-seen static wall/scenery records. No scripts, actors or live save IO.
// This is deliberately not a game loader. Never write the result back.
MapScene townForChecks;
std::vector<MapPatch> fieldGround;
void savedTown() {
    std::ifstream f("Klamath.map",std::ios::binary);
    std::vector<Byte> data((std::istreambuf_iterator<char>(f)),std::istreambuf_iterator<char>());
    if(data.size()<236)return;
    auto field=[&](size_t pos){return int(readBig(data.data()+pos));};
    if(field(0)!=20 || field(40)&2)return;
    int off=236+4*(field(32)+field(48));
    if(off<236 || off+40000>int(data.size()))return;
    static DWORD squares[10000];
    for(int i=0;i<10000;i++)squares[i]=field(off+4*i);
    auto backup=std::make_unique<fo::ObjectTable*[]>(40000);
    auto* old=world::square[0];int map=mapNo(),tile=hero->tile;
    for(int i=0;i<40000;i++){backup[i]=world::objectTable[i];world::objectTable[i]=nullptr;}
    world::square[0]=squares;world::map_number=field(52);
    int count=0,seenExits=0;long long x=0,y=0;
    preview::blockAt=-1;
    for(int pos=off+40000;pos+80<int(data.size());pos+=4) {
        int fid=field(pos+32), type=fid>>24;
        if(type!=2 && type!=3 && type!=5)continue;
        int flags=field(pos+36),pid=field(pos+44),t=field(pos+4);
        if(type==5 && pos+104<=int(data.size())){
            if(unsigned(pid)-0x5000010u>=8 || !validHex(t) || !t || field(pos+40) ||
                (flags&1) || unsigned(field(pos+28))>=6)continue;
            auto* p=object(pid,fid,"");p->flags=flags;p->item.charges=field(pos+88);
            preview::locate(p,t);
            if(flags&fo::ObjectFlag::Seen)++seenExits;
            continue;
        }
        if(type==5 || (pid>>24)!=type || !validHex(t) || (flags&1) || !(flags&fo::ObjectFlag::Seen))continue;
        if(field(pos+40) || unsigned(field(pos+28))>=6 || unsigned(field(pos+24))>=30 || !preview::files.count(fid))continue;
        auto* p=object(pid,fid,"");
        p->flags=flags;p->rotation=field(pos+28);p->frm=field(pos+24);
        if(type==2)preview::proto[p->protoId].scenery.type=static_cast<fo::ScenerySubType>(5);
        preview::locate(p,t);
        x+=t%200;y+=t/200;count++;
    }
    // The original game may have no persistent seen objects on the first visit.
    if(count>4) {
        int focus=(int(y/count))*200+int(x/count);
        auto oldSurvey=survey;survey=Survey{};
        hero->tile=focus;
        beginView(Screen::Area);
        localView.fitView();
        show("klamath");
        int exits=int(std::count_if(localView.scene.labels.begin(),localView.scene.labels.end(),
            [](auto& t){return t.kind==Exit;}));
        if(seenExits>0)check(exits>0 && exits<=seenExits+1,"Show discovered exit grids on the map");
        std::cout<<"Discovered exits "<<seenExits<<" cells, "<<exits<<" groups\n";
        townForChecks=localView.scene;
        // Only the field backdrop shows the normal ground layer. The
        // Pip-Boy image above stays limited to previously explored tiles.
        fieldGround.clear();
        for(int i=0;i<10000;++i){
            int id=int(squares[i]&0xfff);
            if(id<2)continue;
            Point p=floorPos(i);
            if(p.x<-80 || p.y<-36 || p.x>=1690 || p.y>=1180)continue;
            fieldGround.push_back({p.x,p.y,80,36,(4<<24)|id});
        }
        std::cout<<"Klamath fixture  "<<count<<" static objects, "<<localView.scene.floors.size()<<" floor tiles\n";
        check(localView.scene.objects.size()>4,"Static saved town geometry");
        survey=oldSurvey;
    } else std::cout<<"Klamath fixture  no explored geometry, skipping\n";
    for(int i=0;i<40000;i++)world::objectTable[i]=backup[i];
    world::square[0]=old;world::map_number=map;hero->tile=tile;
}
}
