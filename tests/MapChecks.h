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
    beginView(Screen::Area);show("local-map");
    check(localView.scene.contacts.empty(),"No contacts without sensor");
    check(localView.scene.objects.size()>6 && !localView.scene.floors.empty(),"Ground and wall geometry");
    choose({Verb::Plus});show("map-detail");
    choose({Verb::Display});show("map-full");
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
