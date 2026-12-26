// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace scene {
using namespace refit;
using preview::locate;
Obj* landmarkAt(int tile,int pid,int fid,const Str& name,int kind){
    Obj* o=object((2<<24)|pid,(2<<24)|fid,name);
    preview::proto[o->protoId].scenery.type=static_cast<fo::ScenerySubType>(kind);
    locate(o,tile);return o;
}
void location() {
    for(int i=0;i<256;++i) {
        auto& pal=preview::files.at(-10);
        world::cmap[i].R=pal[i*3];world::cmap[i].G=pal[i*3+1];world::cmap[i].B=pal[i*3+2];
    }
    world::map_number=54;world::map_elevation=0;
    constexpr int focus=20100;
    static DWORD squares[10000]{};
    for(int i=0;i<10000;i++)squares[i]=236+(i%5);
    world::square[0]=squares;world::square[1]=squares;
    locate(hero,focus);locate(friend1,focus+202);
    auto* enemy=personAt(21,14,"Неизвестный");
    locate(enemy,focus+1204);locate(trader,focus-203);
    auto* hidden=personAt(22,11,"Скрытый");
    hidden->flags|=1;locate(hidden,focus+2);
    auto* wall=object((3<<24)|12,(3<<24)|333,"Стена");
    locate(wall,focus+5);preview::stopper=wall;preview::blockAt=105;
    auto* stair=landmarkAt(focus-5,1,31,"Лестница",1);
    auto* lift=landmarkAt(focus+404,2,35,"Лифт",2);
    auto* hiddenPoi=landmarkAt(focus+3,3,36,"Медицинская клиника",5);hiddenPoi->flags|=1;
    auto* behind=landmarkAt(focus+9,4,37,"Гостиница",5);
    auto* sign=landmarkAt(focus-601,5,40,"Бар",5);
    for(int i=-8;i<=8;i++) {
        auto* piece=object((3<<24)|18,(3<<24)|336,"Стена");locate(piece,focus+i+1400);
        piece->flags|=fo::ObjectFlag::Seen;
    }
    survey=Survey{};survey.visit(true);
    check(!survey.known(groundIndex(behind->tile)) && survey.known(groundIndex(stair->tile)),"Occluded floor");
    check(services(2)==(1<<Pub),"Only visible services");
    survey.rememberService(trader,Shop);
    check(services(2)==(1<<Pub|1<<Shop),"Visited merchant");
    check(survey.known(groundIndex(lift->tile)),"Known floor tile");
    // A seen landmark behind a wall restores only the stock map geometry.
    // It cannot reveal a service or a different floor.
    behind->flags|=fo::ObjectFlag::Seen;
    survey=Survey{};survey.enter();
    check(survey.known(groundIndex(behind->tile)),"Import seen static floor under an older save");
    MapScene older;older.build(false);
    check(!(services(2)&(1<<Inn)) && std::none_of(older.labels.begin(),older.labels.end(),[](auto& t){return t.kind==Inn;}),
        "Unvisited business stays unknown even when engine marks geometry seen");
    survey.observeTrade(trader,"Гость","Спроси у доктора, где гостиница.");
    check(services(2)==(1<<Pub|1<<Shop),"Third-party mention has no service effect");
    survey.observeTrade(trader,"Гость","Могу тебя вылечить за десять монет.");
    survey.observeTrade(trader,"Гость","Комната стоит двенадцать монет.");
    check(services(2)==(1<<Pub|1<<Shop|1<<Doctor|1<<Inn),"Known offers from this speaker only");
    survey.track(Shop,focus-7);survey.track(Shop,focus-7);
    check(survey.stored==5,"More than one distinct shop is stored once");
    check(service("Амбар с зерном")<0 && service("Бар Бекки")==Pub,"Match real sign boundaries");
    auto old=survey;world::map_elevation=hero->elevation=1;survey.enter();
    check(!survey.known(groundIndex(lift->tile)),"Floor visibility isolated");
    world::map_elevation=hero->elevation=0;survey.enter();
    check(survey.ground==old.ground,"Persistent explored terrain");
    check(std::count_if(survey.places.begin(),survey.places.end(),[](auto& p){return p.kind==Shop;})==2,
        "Both shops return when going downstairs");
    world::map_number=79;survey.visit(true);check(!survey.persistent,"Random encounter is transient");
    world::map_number=54;
    // The same physical edge is made up of a chain of adjacent exits.
    auto savedTags=survey.places;
    survey.places.clear();
    MapScene edge;edge.origin=hexPos(focus);
    std::vector<int> knownExits;
    for(int j=0;j<36;++j)knownExits.push_back(focus+20+j);
    for(int j=0;j<19;++j)knownExits.push_back(focus-32-j);
    survey.add(focus+20,Exit);
    edge.nameLandmarks(knownExits);
    check(edge.labels.size()==2 && edge.labels.front().name!=edge.labels.back().name &&
        edge.labels.front().sign()!=edge.labels.back().sign(),"Distinct edges, live map labels");
    for(const auto& t:edge.labels)check(std::find(knownExits.begin(),knownExits.end(),t.tile)!=knownExits.end(),
        "Exit marker uses an actual discovered tile");
    edge.objects.push_back({edge.origin.x-2670,edge.origin.y-1454,84,97});
    edge.fit(550,320);
    auto badge=edge.badge(0,550,320);
    check(badge.w>0 && edge.hit({badge.cx()+16,badge.cy()+27},{16,27,550,320})==0,"Marker hit includes viewport offset");
    check(edge.fitted && edge.scale()>10 && edge.scale()<22 && edge.dx!=0 && edge.dy!=0,"Fit off-center area");
    int fitPercent=edge.scale();
    edge.enlarge(-1);check(!edge.fitted && edge.scale()<fitPercent,"Decrease from automatic scale");
    edge.fit(550,320);edge.enlarge(1);check(edge.scale()>fitPercent,"Increase from automatic scale");
    edge.fit(310,180);check(edge.scale()<10 && edge.scale()>0,"Quick map can fit very large areas");
    edge.enlarge(1);check(edge.scale()==10,"First step above a small map scale");
    std::unordered_map<int,int> grid;
    for(int t:knownExits)grid[t]=1;
    survey.places.clear();
    edge.nameLandmarks({focus+20,focus+29,focus+51},grid);
    check(edge.labels.size()==1 && edge.labels[0].tile==focus+29,
        "Bridge gaps inside a single exit, exclude unseen edge and never mark a hidden tile");
    edge.nameLandmarks({},std::move(grid));
    check(edge.labels.empty(),"Exit geometry cannot expose an undiscovered transition");
    edge.nameLandmarks({focus,focus+3},{{focus,11},{focus+3,15}});
    check(edge.labels.size()==2,"Keep adjacent routes with different destinations apart");
    survey.places=savedTags;
    beginView(Screen::Area);show("local-map");
    check(localView.scene.contacts.empty(),"No contacts without sensor");
    check(localView.scene.objects.size()>6 && !localView.scene.floors.empty(),"Ground and wall geometry");
    auto& map=localView.scene;
    check(map.fitted && !map.labels.empty(),"Fit initial exploration");
    int pick=int(map.labels.size())-1;
    auto rect=map.badge(pick,localView.viewport.w,localView.viewport.h);
    int mx=localView.viewport.x+rect.cx(),my=localView.viewport.y+rect.cy();
    preview::mx=ui.surface.rect.x+mx*ui.surface.rect.w/canvas().w;
    preview::my=ui.surface.rect.y+my*ui.surface.rect.h/canvas().h;
    process({1,0,mx,my});process({2,0,mx,my});
    check(map.marker==pick && !map.fitted,"Pick a map marker in the viewport");
    choose({Verb::Back,1});check(map.fitted && !pref('M',1) && map.marker<0,"Fit returns to exploration");
    if(map.scale()<100)choose({Verb::Plus});else choose({Verb::Minus});
    int zoomBeforeFull=map.scale();
    show("map-detail");
    choose({Verb::Display});show("map-full");
    check(map.scale()==zoomBeforeFull && !map.fitted,"Full view preserves manual zoom");
    localView.scene.build(true);
    check(localView.scene.contacts.size()==2,"Only living non-hidden targets");
    choose({Verb::Back});
    auto* sensor=item(nullptr,59,42,misc,"Детектор",1,900);
    auto* left=world::i_lhand;world::i_lhand=sensor;
    preview::tapped=0;
    choose({Verb::Button});check(!preview::tapped,"Cannot scan on zero charge");
    sensor->item.charges=2;
    choose({Verb::Button});check(preview::tapped==DIK_S && sensor->item.charges==2,"Game consumes charge");
    world::i_lhand=left;
    Canvas quick;quick.reset(600,380);
    quickMap.scene.build(false);quickMap.paint(quick);
    check(quickMap.scene.contacts.empty() && quickMap.scene.floors.size()==localView.scene.floors.size(),"Quick map shares fog");
    auto count=std::count(quick.px.begin(),quick.px.end(),Byte(0));
    check(count>5000 && count<200000,"Mask transparency");
    preview::dump("map-quick",quick.px,quick.w,quick.h);
    beginView(Screen::Area,800,600);show("map-small");
    world::scr_size.offx=1279;world::scr_size.offy=719;
}
}
