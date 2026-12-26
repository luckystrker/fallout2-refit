// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace refit {
void WorldView::drawChart(){
    auto& c=canvas();
    land.fill({0,0,land.w,land.h},black);
    ui.add(chart,{Verb::Display});
    // Clip to each 50x50 engine cell so unexplored pixels never reach the frame.
    for(int y=0;y<map.height();y+=50)for(int x=0;x<map.width();x+=50) {
        Rect box{sx(x),sy(y),sx(x+50)-sx(x),sy(y+50)-sy(y)};
        if(box.x>=chart.w || box.y>=chart.h || box.right()<=0 || box.bottom()<=0)continue;
        int state=map.cell(x,y).state;
        int index=map.ids[(y/300)*map.cols+x/350];
        if(!state || index<0 || index>=65535)continue;
        land.part(index,{x%350,y%300,50,50},box);
        if(state==1)land.dim(box);
    }
    int px=sx(pos().x),py=sy(pos().y);
    for(auto& t:map.towns) {
        int x=sx(t.x),y=sy(t.y);
        if(x<0 || y<0 || x>=land.w || y>=land.h)continue;
        int radius=limit(sprites.get(artBase+336+t.size).width*zoom/200,10,55);
        Act a{Verb::Select,t.id};
        bool highlight=selected==t.id || (ui.over.v==Verb::Select && ui.over.n==t.id);
        for(int j=-radius;j<=radius;++j) {
            int edge=int(std::sqrt(radius*radius-j*j));
            for(int i=-edge;i<=edge;++i)
                if(std::abs(i)==edge || !((x+i+y+j)%4))land.pixel(x+i,y+j,highlight?amber:olive);
        }
        int w=std::min(160,widthOf(t.title)+12);
        Rect name{limit(x-w/2,1,land.w-w-1),limit(y+radius+1,0,land.h-19),w,18};
        land.dim(name);
        land.text(name,t.title,highlight?cream:green,1,true);
        ui.add({chart.x+name.x,chart.y+name.y,w,name.h},a,t.title);
        int left=std::max(0,x-radius),top=std::max(0,y-radius);
        ui.add({chart.x+left,chart.y+top,std::min(land.w,x+radius+1)-left,std::min(land.h,y+radius+1)-top},a,t.title);
    }
    if(pending.x>=0 && (goal.x!=pending.x || goal.y!=pending.y)){
        land.line(px,py,sx(pending.x),sy(pending.y),olive,true);
    }
    if(goal.x>=0 && !here()){
        int x=sx(goal.x),y=sy(goal.y);
        land.line(px,py,x,y,black);
        land.line(px,py-1,x,y-1,cream,true);
        land.fit(artBase+139,{x-15,y-15,30,30},125);
    }
    land.fit(artBase+(world::getInt(FO_VAR_wmEncounterIconShow)?438:(moving()?138:168)),
             {px-19,py-19,38,38},150);
    c.copy(land,chart.x,chart.y);
    // Keep rounded steel corners and the original day/night dial at native size.
    for(int b=0;b<4;++b){
        int x=b&1?445:8,y=b&2?437:5;
        c.part(136,{x,y,36,36},{b&1?chart.right()-27:chart.x-14,b&2?chart.bottom()-28:chart.y-16,36,36},true);
    }
}
void WorldView::draw(){
    auto& c=canvas();
    drawChart();
    int x=panel.x+9,y=panel.y+7,w=panel.w-18;
    Clock now;now.read();
    bool car=map.driving();
    int hour=now.minutes/60;
    c.fit(artBase+365,{panel.x+17,25,59,35},100,0,(hour+12)%24);
    c.text({panel.x+97,17,panel.w-97,29},tr("КАРТА МИРА","WORLD MAP"),brass,1,true);
    c.text({panel.x+99,51,panel.w-101,22},now.date()+"  "+now.time(),green,1);
    c.text({panel.x+99,77,panel.w-101,22},car?tr("Бак   ","Fuel   ")+num(game::wmCarGasAmount()/800)+"%":(moving()?tr("В пути","Traveling"):tr("Пешком","On foot")),amber,1);
    tubeSearch({x,y,w,26},0,query,typing,tr("Город","Town"));
    y+=32;
    auto towns=list();
    first=limit(first,0,int(towns.size())-lines);
    if(towns.empty())c.text({x,y,w,55},query.empty()?tr("Нет известных мест","No known locations"):tr("Ничего не найдено","No results"),olive,1);
    for(int i=0;i<lines && i+first<int(towns.size());++i){
        auto& t=*towns[first+i];
        Rect row{x,y+23*i,w,22};
        Act a{Verb::Select,t.id,1};
        bool hot=ui.over.v==Verb::Select && ui.over.n==t.id;
        bool on=selected==t.id;
        currentRow(row,on,hot);
        int q=quests.count(t.id);
        c.text({x+7,row.y,w-39,22},t.title,on || hot?green:soft);
        if(q)c.text({x+w-33,row.y,26,22},num(q),amber,2);
        ui.add(row,a,t.title+tr("    Активных заданий ","    Active quests ")+num(q));
    }
    y+=141;
    pageDirections({x,y,w,23},first,lines,int(towns.size()));
    y+=30;
    c.line(x,y,x+w-1,y,90);
    auto* place=map.find(goal.x>=0?selected:int(world::WorldMapCurrArea));
    Str title=place?place->title:goal.x>=0?tr("Точка на карте","Waypoint"):tr("Пустошь","Wasteland");
    {
        Font f(103);c.text({x,y+3,w,29},upper(title),green,1);
    }
    int known=place?services(place->id):0;
    Str labels;
    for(int n=Shop;n<=Inn;++n)if(known&(1<<n)){if(!labels.empty())labels+=" / ";labels+=placeTypes[n];}
    c.text({x,y+31,w,21},place?tr("Активных заданий   ","Active quests   ")+num(quests.count(place->id)):tr("За пределами города","Outside town"),soft,1);
    c.text({x,y+52,w,20},labels.empty()?(place?tr("Нет известных услуг","No known services"):""):labels,olive,1);
    y+=77;
    c.line(x,y,x+w-1,y,90);
    if(goal.x>=0 && !here()){
        Journey f=map.forecast(goal);
        auto eta=now.after(f.minutes);
        c.text({x,y+5,w,20},"~ "+f.length()+"     "+f.duration(),green,1);
        c.text({x,y+28,w,20},tr("Ожидаем   ","ETA   ")+eta.date()+"   "+eta.time(),soft,1);
        if(car)c.text({x,y+51,w,20},tr("Расход   ~ ","Fuel   ~ ")+num(f.gas/800)+tr(",",".")+num(f.gas%800/80)+tr("% бака","% of tank"),
                f.gas>game::wmCarGasAmount()?red:soft,1);
        c.text({x,y+84,w,21},f.unknown?tr("Часть пути не разведана","Part of this route is unexplored"):tr("Без остановок и встреч","Excludes stops and encounters"),olive,1);
    }else{
        c.paragraph({x+10,y+12,w-20,82},moving()?tr("В пути. Выберите точку, чтобы изменить курс.","Traveling. Select a point to change course."):
            tr("Выберите город или точку на карте, чтобы оценить путь. Двойной щелчок начинает движение.","Select a town or point on the map to preview a route. Double-click to travel."),olive);
    }
    bool sameRoute=moving() && pending.x==goal.x && pending.y==goal.y;
    ui.keycap({panel.x,551,75,37},{Verb::Cancel},tr("Сброс","Reset"),tr("Снять выбор, вернуться к отряду","Clear selection and return to party"));
    ui.action({panel.x+80,551,panel.w-80,37},{Verb::Confirm},
        here()?(place?tr("Войти","Enter"):tr("Осмотреться","Explore")):sameRoute?tr("В пути","Traveling"):moving()?tr("Сменить курс","Reroute"):tr("Отправиться","Travel"),0,
        here()?tr("Войти в локацию   [T]","Enter location   [T]"):tr("Подтвердить маршрут   [Enter]","Confirm route   [Enter]"),!sameRoute);
    c.text({chart.x+4,567,chart.w-270,26},!ui.status.empty()?ui.status:
            (moving()?tr("Отряд в пути","Party traveling"):tr("Отряд   ","Party   ")+(map.find(int(world::WorldMapCurrArea))?areaName(int(world::WorldMapCurrArea)):tr("Пустошь","Wasteland"))),green,1);
    x=chart.right()-248;
    ui.keycap({x,563,107,32},{Verb::Source},tr("К отряду","To party"),tr("Вернуться к отряду","Return to party")+keys.hint(Center),following);
    ui.keycap({x+111,563,38,32},{Verb::Minus},"-",tr("Уменьшить","Zoom out"),false,zoom>50);
    c.slit({x+151,567,58,24});c.text({x+151,567,58,24},num(zoom)+"%",green,1);
    ui.keycap({x+211,563,38,32},{Verb::Plus},"+",tr("Увеличить","Zoom in"),false,zoom<200);
}
} // namespace refit
