// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace scene {
using namespace refit;
void worldMap(){
    static CityRecord info[8]{};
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
    check(v.map.ids[19]==358 && v.map.difficulty.size()>=4,"Read game terrain");
    check(v.map.cell(1250,85).state==0,"Unseen sectors");
    auto h=v.map.forecast({900,100});check(h.unknown,"Hidden terrain estimate");
    press(DIK_F,true);press(gameEnglish?DIK_K:DIK_R);press(gameEnglish?DIK_L:DIK_K);press(DIK_RETURN);
    check(v.list().size()==1 && v.list()[0]->id==2 && v.selected==2 && !preview::trips,"Search previews Klamath without setting off");
    press(DIK_ESCAPE);show("world-list");
    choose({Verb::Select,1,1});show("world-route");
    check(v.selected==1 && preview::trips==0,"Preview only");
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
    press(DIK_T);worldInput();check(v.entry==2 && world::mouse_buttons==1 && preview::mx==205,"Town entry down");
    worldInput();check(v.entry==3 && ui.lock && world::mouse_buttons==16,"Town entry release");
    worldInput();check(!v.entry && !ui.lock,"Cancelled town picker restores chart");
    ui.surface.id=-1;ui.surface.owner=nullptr;world::num_windows=0;
    world::window[1]=world::window[2]=nullptr;world::wmAreaInfoList=0;
    world::variables[FO_VAR_Move_on_Car]=0;
    world::game_global_vars[453]=0;preview::pathfinder=0;
    v.leave();
}
}
