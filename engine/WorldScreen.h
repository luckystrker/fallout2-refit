// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace refit {
// Reserve space for known markers and place each caption once. At minimum
// zoom the map may not fit every name. The symbol and the list stay active.
struct ChartLabels {
    std::vector<Rect> reserved;
    Rect bounds;
    Point party,goal,previous;
    static bool overlaps(Rect a,Rect b){
        return a.x<b.right() && b.x<a.right() && a.y<b.bottom() && b.y<a.bottom();
    }
    static bool crosses(Rect r,Point a,Point b){
        if(std::max(a.x,b.x)<r.x || std::min(a.x,b.x)>=r.right() ||
           std::max(a.y,b.y)<r.y || std::min(a.y,b.y)>=r.bottom())return false;
        auto side=[&](int x,int y){return (x-a.x)*(b.y-a.y)-(y-a.y)*(b.x-a.x);};
        int d[]={side(r.x,r.y),side(r.right(),r.y),side(r.right(),r.bottom()),side(r.x,r.bottom())};
        return *std::min_element(d,d+4)<=0 && *std::max_element(d,d+4)>=0;
    }
    bool free(Rect r)const{
        if(r.x<bounds.x || r.right()>bounds.right() || r.y<bounds.y || r.bottom()>bounds.bottom())return false;
        for(auto b:reserved)if(overlaps(r,b))return false;
        return true;
    }
    Rect assign(int x,int y,int radius,int width){
        int left=limit(x-width/2,bounds.x,bounds.right()-width);
        int top=limit(y-9,bounds.y,bounds.bottom()-18);
        int gap=radius+3;
        Point options[]={{left,y+gap},{left,y-gap-18},{x+gap,top},{x-gap-width,top},
                         {x+gap,y+gap},{x-gap-width,y+gap},{x+gap,y-gap-18},{x-gap-width,y-gap-18}};
        Rect fallback{};
        for(auto p:options){
            Rect r{p.x,p.y,width,18};
            if(!free(r))continue;
            if(crosses(r.inner(-2),party,goal) || crosses(r.inner(-2),party,previous)){
                if(!fallback.w)fallback=r;
                continue;
            }
            reserved.push_back(r.inner(-2));
            return r;
        }
        if(fallback.w)reserved.push_back(fallback.inner(-2));
        return fallback;
    }
};
void WorldView::drawChart(){
    auto& c=canvas();
    // An uncharted cell is an empty instrument grid. Draw it without
    // sampling a single pixel of the underlying terrain.
    land.fill({0,0,land.w,land.h},black);
    int mapLeft=std::max(0,sx(0)),mapTop=std::max(0,sy(0));
    int mapRight=std::min(land.w,sx(map.width())),mapBottom=std::min(land.h,sy(map.height()));
    land.fill({mapLeft,mapTop,mapRight-mapLeft,mapBottom-mapTop},100);
    for(int j=0;j<=map.height();j+=50){
        int y=sy(j);
        if(y<mapTop || y>=mapBottom)continue;
        land.line(mapLeft,y,mapRight-1,y,j%300?99:98);
    }
    for(int i=0;i<=map.width();i+=50){
        int x=sx(i);
        if(x<mapLeft || x>=mapRight)continue;
        land.line(x,mapTop,x,mapBottom-1,i%350?99:98);
        for(int j=0;j<=map.height();j+=50){
            int y=sy(j);
            if(y<mapTop || y>=mapBottom)continue;
            land.line(x-2,y,x+2,y,94);
            land.line(x,y-2,x,y+2,94);
        }
    }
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
    bool planned=goal.x>=0 && !here();
    bool ongoing=pending.x>=0 && (goal.x!=pending.x || goal.y!=pending.y);
    Point marker{px,py};
    ChartLabels labels{{{px-19,py-15,38,30}},{3,3,land.w-6,land.h-6},marker,
        planned?Point{sx(goal.x),sy(goal.y)}:marker,ongoing?Point{sx(pending.x),sy(pending.y)}:marker};
    if(planned)labels.reserved.push_back({labels.goal.x-13,labels.goal.y-13,26,26});
    struct Caption {const Town* town;int x,y,radius;bool highlighted;};
    std::vector<Caption> markers;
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
        labels.reserved.push_back({x-radius,y-radius,radius*2+1,radius*2+1});
        markers.push_back({&t,x,y,radius,highlight});
        int left=std::max(0,x-radius),top=std::max(0,y-radius);
        ui.add({chart.x+left,chart.y+top,std::min(land.w,x+radius+1)-left,std::min(land.h,y+radius+1)-top},a,t.title);
    }
    if(ongoing){
        land.line(px,py,sx(pending.x),sy(pending.y),olive,true);
    }
    if(planned){
        int x=sx(goal.x),y=sy(goal.y);
        land.line(px,py,x,y,black);
        land.line(px,py-1,x,y-1,cream,true);
        land.fit(artBase+139,{x-15,y-15,30,30},125);
    }
    // A selected destination has priority in a dense cluster. Hover never
    // moves a caption, so its hit area cannot slip out from under the pointer.
    std::stable_partition(markers.begin(),markers.end(),[&](auto& m){return m.town->id==selected;});
    for(auto& m:markers){
        auto& t=*m.town;
        Rect name=labels.assign(m.x,m.y,m.radius,std::min(176,widthOf(t.title)+12));
        if(!name.w)continue;
        land.dim(name);land.dim(name);
        land.text(name,t.title,m.highlighted?cream:green,1,true);
        ui.add({chart.x+name.x,chart.y+name.y,name.w,name.h},{Verb::Select,t.id},t.title);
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
    if(entry==Choosing || entry==Returning){town.draw(chart,panel);return;}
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
    c.text({x,y+31,w,21},place?tr("Активных заданий   ","Active quests   ")+num(quests.count(place->id)):tr("За пределами города","Outside town"),soft,1);
    c.text({x,y+52,w,20},place?townServices(place->id):"",olive,1);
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
