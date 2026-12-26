// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace refit {
// This is the stock 1.02d flags word read by automap() and reset by the
// engine on each entry. Use the native S handler so charges are never duplicated.
constexpr DWORD automapFlagsWord=0x5108C4;
struct LocalView final:View {
    MapScene scene;
    Rect viewport,legend;
    bool full=false;
    int listStart=0,rows=0,pressedX=0,pressedY=0;
    int source()const override{return sfall::LoadGameHook::interfaceWID;}
    bool available()const override{return inLocation() && lookup(source());}
    Rect layout()const override{
        int k=uiScale?uiScale:(screenW()>=2240 && screenH()>=1100?2000:1000);
        return {0,0,limit((screenW()-6)*1000/k,792,1900),limit((screenH()-6)*1000/k,478,1100)};
    }
    bool activeSensor()const{return (world::getInt(automapFlagsWord)&4)!=0;}
    Obj* detector()const{
        for(int i:{1,2})if (auto* item=gear(player(),i))if(item->protoId==59)return item;
        return nullptr;
    }
    int legendWidth()const{return full?0:limit((canvas().w-80)*24/100,206,335);}
    void fitView(){
        int side=legendWidth();
        scene.fit(canvas().w-80-(side?side+14:0),canvas().h-190);
    }
    void zoomBy(int amount,Point at={}){
        int old=scene.scale();
        scene.enlarge(amount,at);
        if(scene.scale()!=old)setPref('M',1,scene.zoom+1);
    }
    void init() override {
        auto& b=ui.background;
        b.reset(canvas().w,canvas().h);
        terminalFrame(b,{0,0,b.w,b.h});
        scene=MapScene{};scene.zoom=limit(pref('M',1)-1,0,7);
        if(!pref('M',1))scene.zoom=3;
        full=pref('M',2)!=0;listStart=0;
        scene.details=!pref('M',3);
        scene.build(activeSensor());
        if(!pref('M',1))fitView();
        pressedX=pressedY=0;
    }
    void leave()override{scene=MapScene{};}
    void tick(DWORD) override {
        if (scene.sensor!=activeSensor() || scene.level!=mapNo()*3+floorNo()) {
            scene.build(activeSensor());if(scene.fitted)fitView();ui.dirty=true;
        }
        if(ui.pressed.v==Verb::Inspect && ui.dragging) {
            scene.fitted=false;
            scene.dx=limit(pressedX+ui.mx-ui.downX,-4600,4600);
            scene.dy=limit(pressedY+ui.my-ui.downY,-3400,3400);
        } else if(!ui.dragging) {pressedX=scene.dx;pressedY=scene.dy;}
    }
    void draw()override {
        auto& c=canvas();int x=42,w=c.w-80;
        int left=x+10;
        int side=legendWidth();
        legend={x+w-side,88,side,c.h-194};
        viewport={x,87,w-side-(side?14:0),c.h-190};
        auto title=msg(8,200+mapNo()*3+floorNo());
        if (title.empty())title=areaName(currentArea());
        {
            Font f(103);
            c.text({x,41,w-280,28},upper(title),green);
        }
        c.text({x+w-277,43,277,25},tr("ЭТАЖ ","LEVEL ")+num(floorNo()+1)+tr("      МАСШТАБ ","      ZOOM ")+num(scene.scale())+"%",soft,2);
        scene.draw(c,viewport);
        ui.add(viewport,{Verb::Inspect});
        if(side) {
            int sy=legend.y;
            c.text({legend.x,sy,side,20},tr("ОРИЕНТИРЫ","LANDMARKS"),green);
            c.line(legend.x,sy+26,legend.right(),sy+26,88,true);
            rows=std::max(1,(legend.h-102)/27);
            listStart=limit(listStart,0,int(scene.labels.size())-rows);
            ui.add(legend,{Verb::Scroll});
            for(int j=0;j<rows && j+listStart<int(scene.labels.size());++j) {
                int i=j+listStart;auto& tag=scene.labels[i];
                Rect row{legend.x,sy+32+j*27,side-9,25};
                Act a{Verb::Select,i};
                currentRow(row,i==scene.marker,ui.over==a);
                c.text({row.x+1,row.y,31,25},tag.sign(),green,1);
                c.text({row.x+35,row.y,row.w-38,25},tag.name,soft);
                ui.add(row,a,tr("Показать на карте","Show on map"));
            }
            if(scene.labels.empty())c.paragraph({legend.x,sy+34,side-6,79},tr("Пока ничего не отмечено","No markers yet"),olive);
            rail({legend.right()-4,sy+32,3,rows*27},listStart,rows,int(scene.labels.size()));
            c.line(legend.x,legend.bottom()-64,legend.right(),legend.bottom()-64,88,true);
            MapScene::actor(c,{legend.x+11,legend.bottom()-49},true);
            c.text({legend.x+26,legend.bottom()-59,48,20},tr("Вы","You"),soft);
            MapScene::actor(c,{legend.x+79,legend.bottom()-49},false);
            c.text({legend.x+93,legend.bottom()-59,side-94,20},tr("Отряд","Party"),soft);
            c.text({legend.x,legend.bottom()-36,side,21},scene.sensor?tr("Детектор включён","Scanner on"):tr("Детектор выключен","Scanner off"),scene.sensor?green:olive);
        }
        int y=c.h-86;
        int x2=x;
        int extra=std::max(0,w-822);
        if(extra>0)x2+=extra/2;
        int startX=x2;
        auto button=[&](int bw,Act act,Str title,Str hint,bool lit=false,bool enabled=true){
            tubeKey({x2,y,bw-5,27},act,title,lit,hint,enabled);x2+=bw;
        };
        button(43,{Verb::Minus},"-",tr("Уменьшить","Zoom out"),false,scene.scale()>10);
        button(43,{Verb::Plus},"+",tr("Увеличить","Zoom in"),false,scene.scale()<100);
        button(87,{Verb::Back},tr("К герою","Center"),tr("Центрировать","Center map")+keys.hint(Center));
        button(85,{Verb::Back,1},tr("Вписать","Fit"),tr("Показать всю изученную часть","Fit explored area"),scene.fitted);
        button(w>870?174:126,{Verb::Display},full?tr("Легенда","Legend"):tr("Во весь экран","Full screen"),tr("Пробел","Space"),full);
        button(w>870?142:117,{Verb::Toggle},tr("Детали","Details"),tr("Показать текстуры и декорации","Show textures and scenery"),scene.details);
        auto* device=detector();
        button(133,{Verb::Button},tr("Детектор","Scanner")+(device?" "+num(device->item.charges):""),tr("Детектор движения в одной из рук   [S]","Motion sensor in either hand   [S]"),scene.sensor,!scene.sensor);
        button(x+w+5-x2-(startX-x),{Verb::Close},tr("Закрыть","Close"),tr("Закрыть карту","Close map")+keys.closeHint(AreaMap));
        c.text({left,y+32,w-20,17},ui.status.empty()?tr("Перетаскивание сдвигает карту. Колесо меняет масштаб. Щелчок выбирает метку.","Drag to pan. Scroll to zoom. Click a marker to select it."):ui.status,ui.status.empty()?olive:green,1);
    }
    void seek(int,int pos)override{listStart=pos;}
    void scroll(Act a,int n)override{
        if(a.v==Verb::Scroll || a.v==Verb::Select || a.v==Verb::Rail)listStart+=n;
        else zoomBy(-n,viewport.inside(ui.mx,ui.my)?Point{ui.mx-viewport.cx(),ui.my-viewport.cy()}:Point{});
    }
    void click(Act a,Event e,bool)override {
        if(a.v==Verb::Display){full=!full;setPref('M',2,full);if(scene.fitted)fitView();}
        if(a.v==Verb::Back && a.n==1){fitView();setPref('M',1,0);}
        else if(a.v==Verb::Back || (a.v==Verb::Inspect && e.code==1))scene.center();
        if(a.v==Verb::Inspect && !e.code){
            int i=scene.hit({e.x,e.y},viewport);
            if(i>=0){
                scene.center(i);
                listStart=std::max(0,i-rows/2);
                if(full)ui.message(scene.labels[i].sign()+"  "+scene.labels[i].name);
            }
        }
        if(a.v==Verb::Select)scene.center(a.n);
        if(a.v==Verb::Toggle){scene.details=!scene.details;setPref('M',3,!scene.details);}
        if(a.v==Verb::Minus || a.v==Verb::Plus)zoomBy(a.v==Verb::Plus?1:-1);
        if(a.v==Verb::Button && !activeSensor()) {
            Obj* device=detector();
            if(!device || device->item.charges<=0)
                ui.message(device?tr("У детектора кончился заряд","The motion sensor is out of charge"):tr("Возьмите детектор движения в руку","Equip the motion sensor"));
            else requestAction('s',DIK_S);
        }
    }
    void key(Event e)override {
        if(keys.pressed(e,Center)){scene.center();return;}
        switch(e.code){
        case DIK_ESCAPE:closeScreen();break;
        case DIK_SPACE:click({Verb::Display},e,false);break;

        case DIK_EQUALS:case DIK_ADD:click({Verb::Plus},e,false);break;
        case DIK_MINUS:case DIK_SUBTRACT:click({Verb::Minus},e,false);break;
        case DIK_S:click({Verb::Button},e,false);break;
        case DIK_LEFT:scene.fitted=false;scene.dx+=36;break;
        case DIK_RIGHT:scene.fitted=false;scene.dx-=36;break;
        case DIK_DOWN:scene.fitted=false;scene.dy-=28;break;
        case DIK_UP:scene.fitted=false;scene.dy+=28;break;
        case DIK_L:case DIK_H:
            if (scene.details!=(e.code==DIK_H))click({Verb::Toggle},e,false);
            break;
        }
    }
};
LocalView localView;
struct QuickMap {
    MapScene scene;
    Surface surface;
    int key=DIK_M;
    bool held=false;
    DWORD drawn=0;
    void paint(Canvas& c) {
        c.reset(c.w,c.h,0);
        c.slit({0,0,c.w,28});
        c.text({12,0,c.w-24,28},areaName(currentArea())+tr("   /   Этаж ","   /   Level ")+num(floorNo()+1),green,1);
        scene.draw(c,{1,28,c.w-2,c.h-30},true);
    }
    void hide() {
        if(surface.id>=0)surface.destroy();
        scene.ready=false;drawn=0;
    }
    void update(bool worldView) {
        if(!worldView || !held || !inLocation()) {hide();return;}
        if(!surface.ready()) {
            int w=std::min(640,screenW()-40),h=std::min(398,screenH()-120);
            if(!surface.create(w,h,centerRect(w,h,uiScale),fo::WinFlags::Transparent|fo::WinFlags::MoveOnTop))return;
        }
        if(drawn && nowMs()-drawn<100)return;
        if(!scene.ready || scene.anchor!=player()->tile || scene.level!=survey.floor || !drawn || nowMs()-drawn>480) {
            scene.build(false);
            scene.fit(surface.raster.w,surface.raster.h-30);
            Font f;paint(surface.raster);surface.show();drawn=nowMs();
        }
    }
};
QuickMap quickMap;
} // namespace refit
