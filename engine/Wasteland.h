// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace refit {
struct WorldView final:View {
    Geography map;
    Canvas land;
    Rect chart{},panel{};
    Point focus{},goal{-1,-1},pending{-1,-1},last{},lastTap{},origin{};
    bool sliding=false;
    int selected=-1,travellingTo=-1,zoom=100,first=0,entry=0;
    DWORD lastUpdate=0,lastStep=0;
    bool following=true,typing=false,wasMoving=false;
    Str query;
    static constexpr int lines=6;
    static bool moving(){return Geography::moving();}
    static Point pos(){return Geography::position();}
    int source()const override{return int(world::wmBkWin);}
    bool available()const override{return source()>0 && lookup(source()) && world::wmBkWinBuf &&
        world::getInt(FO_VAR_wmInterfaceWasInitialized) && Geography::usable();}
    bool editing()const override{return typing;}
    bool modal()const override{return entry!=0;}
    Rect layout()const override{return {0,0,screenW()<1100?818:1140,610};}
    int sx(int x)const{return chart.w/2+(x-focus.x)*zoom/100;}
    int sy(int y)const{return chart.h/2+(y-focus.y)*zoom/100;}
    Point unproject(int x,int y)const{
        return {focus.x+(x-chart.cx())*100/zoom,focus.y+(y-chart.cy())*100/zoom};
    }
    void clamp(){
        int dx=std::min(map.width()/2,chart.w*50/zoom);
        int dy=std::min(map.height()/2,chart.h*50/zoom);
        focus.x=limit(focus.x,dx,map.width()-dx);
        focus.y=limit(focus.y,dy,map.height()-dy);
    }
    void zoomBy(int delta){
        bool under=chart.inside(ui.mx,ui.my);
        auto before=unproject(ui.mx,ui.my);
        zoom=limit(zoom+delta*25,50,200);
        if(under){
            auto after=unproject(ui.mx,ui.my);
            focus.x+=before.x-after.x;focus.y+=before.y-after.y;
        }
        clamp();
    }
    void center(){
        following=true;focus=pos();clamp();
    }
    void init()override{
        *this=WorldView{};
        map.load();
        auto& c=ui.background;
        chart={22,21,c.w-355,c.h-92};panel={c.w-307,112,280,422};
        c.part(136,{480,332,148,80},{0,0,c.w,c.h},false,true);
        c.panel(136,{0,0,486,480},{0,0,chart.right()+14,c.h-49},33,37,true,true);
        c.part(136,{478,0,161,9},{chart.right()+13,0,c.w-chart.right()-13,9},false,true);
        c.part(136,{630,0,10,480},{c.w-10,0,10,c.h},false,true);
        c.part(136,{2,471,637,9},{0,c.h-9,c.w,9},false,true);
        c.part(136,{0,33,11,360},{0,c.h-53,11,45},false,true);
        c.part(136,{514,36,93,88},{panel.x,14,93,88});
        c.panel(136,{491,121,144,209},{panel.x-10,panel.y-9,panel.w+20,panel.h+19},12,12);
        c.fill(panel,100);
        c.plate({panel.x+97,17,panel.w-97,29});
        c.slit({panel.x+99,51,panel.w-101,22});
        c.slit({panel.x+99,77,panel.w-101,22});
        c.slit({20,c.h-42,chart.w-260,26});
        c.screw(c.w-22,c.h-23);
        land.reset(chart.w,chart.h);
        wasMoving=moving();last=pos();center();
    }
    void leave()override{*this=WorldView{};}
    std::vector<const Town*> list()const{
        std::vector<const Town*> result;
        auto keyword=normalized(query);
        for(auto& t:map.towns)
            if(keyword.empty() || normalized(t.title).find(keyword)!=Str::npos)result.push_back(&t);
        return result;
    }
    void select(Point p,int id){
        if(!map.valid(p.x,p.y))return;
        goal=p;selected=id;
        ui.status.clear();
    }
    void clearPlan(){
        goal=pending;selected=travellingTo;
    }
    bool here()const{
        return !moving() && (goal.x<0 || (goal.x==pos().x && goal.y==pos().y) ||
            (selected>=0 && selected==int(world::WorldMapCurrArea)));
    }
    void start(){
        if(here()){
            if(entry || moving())return;
            entry=1;lastStep=nowMs();ui.events.clear();return;
        }
        if(!map.valid(goal.x,goal.y) || (goal.x==pos().x && goal.y==pos().y))return;
        if (game::wmWorldPosInvalid(goal.x,goal.y)&1){ui.message(tr("Туда не пройти. Выберите другую точку.","Impassable. Pick another destination."));return;}
        pending=goal;travellingTo=selected;
        game::wmPartyInitWalking(goal.x,goal.y);
        center();wasMoving=moving();
        if(!wasMoving){pending={-1,-1};travellingTo=-1;ui.message(tr("Движение недоступно","Travel unavailable"));}
    }
    // Called once by the outer game map loop, never by a nested town selector.
    // Translate Enter into the two game mouse events expected for the party
    // marker. No OS input, no map load or guess at the correct entrance.
    void input(){
        if(!entry)return;
        auto* from=lookup(source());
        if(!from || !ui.surface.ready() || moving()){entry=0;return;}
        if(entry==3){
            entry=0;ui.lock=false;ui.hide(source());ui.dirty=true;center();return;
        }
        if(entry==1)game::wmInterfaceCenterOnParty();
        int x=22+pos().x-world::wmWorldOffsetX,y=21+pos().y-world::wmWorldOffsetY;
        if(x<22 || x>=from->width || y<21 || y>=from->height){
            entry=0;ui.message(tr("Вернитесь к отряду","Return to your party"));return;
        }
        game::mouse_set_position(from->wRect.left+x,from->wRect.top+y);
        world::mouse_buttons=entry==1?1:16;
        if(entry==2){
            ui.lock=true;ui.events.clear();game::win_hide(ui.surface.id);ui.reveal();
        }
        ++entry;
    }
    void panTo(int x,int y) {
        if(!sliding)origin=focus;
        sliding=true;following=false;
        focus.x=origin.x+(ui.downX-x)*100/zoom;
        focus.y=origin.y+(ui.downY-y)*100/zoom;
        clamp();
    }
    void tick(DWORD now)override{
        if(ui.dragging && ui.downButton==0 && chart.inside(ui.downX,ui.downY))panTo(ui.mx,ui.my);
        else sliding=false;
        if(entry && now-lastStep>1200){entry=0;ui.message(tr("Выбор входа недоступен. F8 открывает старую карту.","Entrance selection unavailable. F8 opens the original map."));}
        if(now-lastUpdate<65)return;
        lastUpdate=now;
        auto p=pos();
        if(last.x!=p.x || last.y!=p.y || moving()!=wasMoving) {
            last=p;
            if(following)center();
            if(!moving() && wasMoving) {
                if(goal.x==pending.x && goal.y==pending.y){goal={-1,-1};selected=-1;}
                pending={-1,-1};travellingTo=-1;
            }
            wasMoving=moving();
            map.update();ui.dirty=true;
        }
    }
    void key(Event e)override{
        if(entry)return;
        if(typing && e.code==DIK_RETURN && !query.empty()){
            auto found=list();
            if(found.empty()){ui.message(tr("Нет известных мест с таким названием","No known locations match"));return;}
            auto* t=found[limit(first,0,int(found.size())-1)];
            select({t->x,t->y},t->id);focus=goal;following=false;clamp();
            typing=false;return;
        }
        if(filterKey(e,query,typing)){first=0;return;}
        int k=e.code;
        if(k==DIK_ESCAPE){query.clear();clearPlan();return;}
        if(keys.pressed(e,Center) || k==DIK_SPACE){center();return;}
        if(k==DIK_RETURN){start();return;}
        if(k==DIK_T && !moving()){goal={-1,-1};selected=-1;start();return;}
        if(k==DIK_EQUALS || k==DIK_ADD){zoomBy(1);return;}
        if(k==DIK_MINUS || k==DIK_SUBTRACT){zoomBy(-1);return;}
        if(k==DIK_PGUP || k==DIK_PGDN){first+=k==DIK_PGUP?-lines:lines;return;}
        int dx=(k==DIK_RIGHT || keys.pressed(e,East))-(k==DIK_LEFT || keys.pressed(e,West));
        int dy=(k==DIK_DOWN || keys.pressed(e,South))-(k==DIK_UP || keys.pressed(e,North));
        if(dx || dy){
            following=false;focus.x+=dx*70;focus.y+=dy*70;clamp();
        }
    }
    void click(Act a,Event e,bool twice)override{
        if(entry)return;
        if(filterClick(a,query,typing)){first=0;return;}
        if(e.code){clearPlan();return;}
        if(a.v==Verb::Prev)first-=lines;
        if(a.v==Verb::Next)first+=lines;
        if(a.v==Verb::Plus || a.v==Verb::Minus)zoomBy(a.v==Verb::Plus?1:-1);
        if(a.v==Verb::Source)center();
        if(a.v==Verb::Confirm)start();
        if(a.v==Verb::Cancel){clearPlan();center();}
        if(a.v==Verb::Select){
            auto* t=map.find(a.n);
            if(t){
                auto p=Point{t->x,t->y};select(p,t->id);
                if(a.pane && !twice){focus=p;following=false;clamp();}
                if(twice)start();
            }
        }
        if(a.v==Verb::Display){
            auto p=unproject(e.x,e.y);
            if(!map.valid(p.x,p.y))return;
            if(std::abs(p.x-pos().x)<7 && std::abs(p.y-pos().y)<7 && !moving()){
                p=pos();select(p,world::WorldMapCurrArea);
            }else select(p,-1);
            if(twice && std::abs(lastTap.x-e.x)+std::abs(lastTap.y-e.y)<12)start();
            lastTap={e.x,e.y};
        }
    }
    void scroll(Act,int n)override{if(chart.inside(ui.mx,ui.my))zoomBy(-n);else first+=n;}
    void drag(Act,Act,Event e)override{
        if(!chart.inside(ui.downX,ui.downY))return;
        panTo(e.x,e.y);sliding=false;
    }
    void drawChart();
    void draw()override;
};
WorldView worldView;
void worldInput(){if(current==&worldView)worldView.input();}
} // namespace refit
