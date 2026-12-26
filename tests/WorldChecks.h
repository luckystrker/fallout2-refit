// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace scene {
using namespace refit;
void worldMap(){
    CityRecord info[8]{};
    preview::trips=preview::pathfinder=0;
    world::game_global_vars[453]=0;
    world::variables[FO_VAR_Move_on_Car]=0;
    if(gameEnglish){
        const char* names[]={"Arroyo","The Den","Klamath","Modoc","Vault City"};
        for(int i=0;i<5;++i)preview::messages[{8,1500+i}]=names[i];
    }
    world::wmAreaInfoList=DWORD(info);world::variables[FO_VAR_wmMaxAreaNum]=8;
    world::wmNumHorizontalTiles=4;world::wmMaxTileNum=20;
    world::world_xpos=388;world::world_ypos=138;world::WorldMapCurrArea=2;world::In_WorldMap=0;
    int coords[8][2]={{184,133},{473,272},{373,122},{923,272},{1223,322},{518,411},{720,830},{565,729}};
    for(int i=0;i<8;++i){
        info[i].id=i;info[i].x=coords[i][0];info[i].y=coords[i][1];info[i].size=i?2:1;
        preview::seen[i]=i==2?2:i<5?1:0;
    }
    setPref('L',0xf0000+1,(1<<Shop)|(1<<Inn));
    Journey oneDay;oneDay.minutes=1440;oneDay.distance=10;
    check(oneDay.length()==tr("1,0 кл.","1.0 tile") && oneDay.duration().find('0')==Str::npos,
        "Decimal point, singular and whole days");
    check(Geography::usable(),"Local world dimensions");
    beginView(Screen::Map);
    auto& v=worldView;
    show("world");check(v.map.towns.size()==5 && !v.map.find(5),"Known towns only");
    {
        auto known=v.map.towns;auto cells=v.map.cells;
        v.map.towns={{0,204,138,1,tr("Арройо","Arroyo")},{2,405,138,2,tr("Кламат","Klamath")},
                     {23,344,104,0,tr("Ядовитые пещеры","Toxic Caves")}};
        for(int y=0;y<v.map.height()/50;++y)for(int x=0;x<v.map.width()/50;++x){
            auto& tile=v.map.cells[y*v.map.cols*7+x];
            tile.state=y==2 && x>=4 && x<9?2:y>=1 && y<=3 && x>=3 && x<10?1:0;
        }
        v.select({344,104},23);
        for(int z:{50,75,100,125,150,175,200}){
            v.zoom=z;v.center();
            show(z==100?"world-caves":"world-caves-"+num(z));
            int px=v.sx(388)+v.chart.x,py=v.sy(138)+v.chart.y;
            std::vector<Rect> names;
            for(auto& a:ui.areas)if(a.action.v==Verb::Select && !a.action.pane && a.box.h==18){
                auto r=a.box;
                check(!ChartLabels::overlaps({px-19,py-15,38,30},r),"Caption clear of party");
                check(!ChartLabels::crosses(r,{px,py},{v.sx(344)+v.chart.x,v.sy(104)+v.chart.y}),
                    "Caption leaves the short route visible");
                check(ui.hit(r.cx(),r.cy()).action==a.action,"Caption remains a clickable destination");
                for(auto b:names)check(!ChartLabels::overlaps(r,b),"Town labels never overlap");
                names.push_back(r);
            }
            check(names.size()==3,"All three labels fit at zoom "+num(z));
            int x=v.sx(525),y=v.sy(225);
            check(v.land.px[y*v.land.w+x]==100 && v.land.px[v.sy(200)*v.land.w+v.sx(500)]==94,
                "Only the blank instrument grid can appear in unknown territory");
        }
        v.map.towns=known;v.map.cells=cells;v.clearPlan();v.zoom=100;v.center();
    }
    check(v.map.ids[19]==358 && v.map.difficulty.size()>=4,"Read game terrain");
    check(v.map.cell(1250,85).state==0,"Unseen sectors");
    auto h=v.map.forecast({900,100});check(h.unknown,"Hidden terrain estimate");
    press(DIK_F,true);press(gameEnglish?DIK_K:DIK_R);press(gameEnglish?DIK_L:DIK_K);press(DIK_RETURN);
    check(v.list().size()==1 && v.list()[0]->id==2 && v.selected==2 && !preview::trips,"Search previews Klamath without setting off");
    press(DIK_ESCAPE);show("world-list");
    choose({Verb::Select,1,1});show("world-route");
    check(v.selected==1 && preview::trips==0,"Preview only");
    auto savedCell=v.map.cells[2*(v.map.cols*7)+7];
    v.map.cells[2*(v.map.cols*7)+7]={2,3};
    world::setInt(0x51DEAC)=0;
    check(v.map.forecast({389,138}).minutes==90 && world::getInt(0x51DEAC)==0,
        "Terrain clock counts each failed walking tick without changing game state");
    world::setInt(0x51DEAC)=3;
    check(v.map.forecast({389,138}).minutes==30 && v.map.forecast({390,138}).minutes==120,
        "Terrain clock wraps from four to one and evaluates each step");
    v.map.cells[2*(v.map.cols*7)+7]=savedCell;world::setInt(0x51DEAC)=0;
    auto walk=v.map.forecast(v.goal);
    preview::pathfinder=1;auto fast=v.map.forecast(v.goal);
    check(fast.minutes<walk.minutes && !walk.gas,"Pathfinder adjustment");
    preview::pathfinder=3;
    auto master=v.map.forecast(v.goal);
    check(std::abs(master.minutes*4-walk.minutes)<=2,"Third rank in the installed pathfinder formula");
    preview::routeTime=0.5;
    check(std::abs(v.map.forecast(v.goal).minutes*2-master.minutes)<=1,"Apply the live sfall script multiplier");
    preview::pathfinder=1;preview::routeTime=1.0;
    world::variables[FO_VAR_Move_on_Car]=1;
    auto car=v.map.forecast(v.goal);
    check(car.gas>0 && car.minutes<fast.minutes,"Vehicle forecast");
    world::game_global_vars[453]=1;
    check(v.map.forecast(v.goal).gas==car.gas/2,"Fuel regulator");
    show("world-car");
    choose({Verb::Confirm});check(preview::trips==1 && v.moving(),"Start native travel");
    show("world-moving");
    choose({Verb::Select,0,1},true);check(preview::trips==2 && preview::lastX<300,"Change course");
    v.select({0,5},-1);v.start();check(preview::trips==2,"Invalid destination rejected");
    press(DIK_ESCAPE);check(v.selected==0,"Restore active route");
    world::In_WorldMap=0;world::WorldMapCurrArea=2;v.tick(nowMs()+80);
    check(v.here() && v.goal.x<0,"Arrive and clear course");
    press(DIK_EQUALS);check(v.zoom==125,"World zoom");
    ui.downX=v.chart.cx();ui.downY=v.chart.cy();
    auto f=v.focus;v.panTo(ui.downX-70,ui.downY);auto during=v.focus;
    v.drag({},{},{2,0,ui.downX-70,ui.downY});
    check(v.focus.x==during.x && v.focus.y==during.y,"Panning follows the held button and stops at release");
    check(v.focus.x>=f.x && !v.following,"Chart panning");
    press(DIK_HOME);check(v.following,"Follow party");
    beginView(Screen::Map,800,600);v.select({947,300},3);show("world-compact");
    press(DIK_ESCAPE);
    fo::Window orig{},ours{};
    orig.wID=1;orig.width=640;orig.height=480;ours.wID=2;
    world::wmBkWin=1;world::num_windows=3;world::window[1]=&orig;world::window[2]=&ours;
    world::window_index[1]=1;world::window_index[2]=2;ui.surface.id=2;ui.surface.owner=&ours;
    orig.wRect.left=80;orig.wRect.top=60;
    townRouting=markerRouting=true;
    int trips=preview::trips;
    check(worldInput(333)==333,"Discard no input in normal travel");
    preview::mx=39;preview::my=21;world::mouse_buttons=0;
    press(DIK_T);worldInput();
    check(v.entry==v.Marker && v.releaseMarker() && v.entry==v.Submitted && !v.releaseMarker() &&
        !ui.lock && !world::mouse_buttons && preview::mx==39 && preview::my==21 &&
        world::getInt(v.markerPressed)==1,"A single visit without moving the cursor or sending a mouse event");
    world::In_WorldMap=1;worldInput();
    check(!v.entry && !ui.lock && !world::getInt(v.markerPressed),"Refused entrance never locks input");
    world::In_WorldMap=0;
    auto& city=info[2];city.visited=2;city.entrances=5;city.mapFid=artBase+158;
    int doors[5][4]={{1,309,203,11},{0,155,264,12},{1,-1,-1,14},{1,292,315,15},{0,-1,-1,17}};
    for(int n=0;n<5;++n)for(int j=0;j<4;++j)city.entrance[n][j]=doors[n][j];
    preview::messages[{19,220}]=tr("Центр города","Downtown");
    preview::messages[{19,223}]=tr("Пещеры охотников","Trapper caves");
    world::mouse_buttons=0;preview::mx=17;preview::my=42;
    press(DIK_T);check(worldInput()=='t' && v.entry==v.Submitted && !world::mouse_buttons &&
        !world::getInt(v.markerPressed) && preview::mx==17 && preview::my==42,
        "A discovered town enters by command without a cursor jump");
    check(townInput()==-1 && v.entry==v.Choosing && v.town.doors.size()==2,"Expose only discovered entrances");
    check(v.town.doors[0].name==tr("Центр города","Downtown") &&
        v.town.doors[1].name==tr("Пещеры охотников","Trapper caves"),"Entrance names come from WORLDMAP.MSG");
    show("world-town");
    choose({Verb::Entrance,1});check(townInput()==-1 && v.town.cursor==1,"Selection precedes confirmation");
    choose({Verb::Confirm});check(townInput()=='4',"Visible second row resolves to native fourth entrance");
    worldInput();check(!v.entry && !ui.lock,"Return from picker keeps chart interactive");
    press(DIK_T);worldInput();townInput();press(DIK_ESCAPE);
    check(townInput()==27,"Cancel town selection");worldInput();
    press(DIK_T);worldInput();townInput();press(DIK_2);
    city.entrance[3][0]=0;check(townInput()==27,"Closed entrance checked again before entering");
    worldInput();press(DIK_T);worldInput();townInput();show("world-one-door");
    choose({Verb::Entrance,0,1});check(townInput()=='1',"Choose using a discovered map marker");
    worldInput();
    check(!ui.lock && !v.entry && preview::trips==trips,"Town selection never starts a walk");
    world::mouse_buttons=0;world::setInt(v.markerPressed)=0;
    townRouting=markerRouting=false;
    ui.surface.id=-1;ui.surface.owner=nullptr;world::num_windows=0;
    world::window[1]=world::window[2]=nullptr;world::wmAreaInfoList=0;
    world::variables[FO_VAR_Move_on_Car]=0;
    world::game_global_vars[453]=0;preview::pathfinder=0;
    v.leave();
}
}
