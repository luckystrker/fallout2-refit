// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace refit {
// The key bank has its own GNW surface. Nothing behind the empty space
// between the rail, the order strip and the main instruments captures clicks.
struct QuickBelt {
    bool expanded=false;
    static constexpr int cellW=58;
    bool open()const{
        if(option(BeltMode))return option(BeltMode)==1;
        for(int i=0;i<10;++i)if(assignment(player(),i))return true;
        return false;
    }
    void toggle(){
        int mode=expanded?2:1;
#ifndef REFIT_PREVIEW
        std::vector<IniEdit> op{{prefsPath,"Options","Belt",num(mode),{}}};
        if(!persist(op))logbook.add(tr("Положение панели изменено до выхода из игры","Panel position changed for this session only"),amber);
#endif
        settings.value[BeltMode]=mode;
    }
    void cell(Panel& p,int i,Rect slot){
        auto h=shortcut(player(),i);
        auto cmd=Act{Verb::HotSlot,i};
        bool active=field.targetSlot==i;
        drawSlot(p.surface.raster,slot,h,i,p.over==cmd,p.pressed==cmd || active);
        Str hint=h.title.empty()?tr("Предмет из инвентаря или навык","Inventory item or skill"):h.title;
        hint+=keys.hint(Slot1+i);
        if(h.pid)hint+=h.count?"   x"+num(h.count):tr("   Нет в запасе","   Out of stock");
        if(h.kind==weapon)hint+=tr("    ПКМ   Во вторую руку","    Right-click for the other hand");
        if(h.kind==drug)hint+=tr("    ПКМ   Выбрать цель","    Right-click to choose a target");
        if(h.pid || h.skill>=0)hint+=tr("    Ctrl + ПКМ    Убрать","    Ctrl + right-click    Clear");
        int cost=quickCost(h);
        if(!affordable(cost))p.surface.raster.dim(slot.inner(4));
        p.add(slot,cmd,priceHint(hint,cost));
    }
    void paint(Panel& p,int columns,int step){
        auto& c=p.surface.raster;int w=c.w,h=c.h;
        Rect r{0,0,w,h};
        c.metal(r);
        Act toggle{Verb::BeltLatch};
        bool hot=p.over==toggle;
        Str hint=(expanded?tr("Свернуть быстрые слоты","Collapse quick slots"):tr("Показать быстрые слоты","Show quick slots"))+keys.hint(ToggleBelt);
        if(!expanded){
            c.panel(119,{0,0,86,32},r.inner(3),5,5);
            c.decal(83,11,12);
            for(int i=0;i<3;++i){
                c.line(9,27+i,14,22+i,hot?cream:sand);
                c.line(9,27+i,14,32+i,hot?cream:sand);
            }
            for(int i=0;i<4;++i){
                c.line(8,42+i*3,18,42+i*3,ink);
                c.line(8,43+i*3,18,43+i*3,ash);
            }
            p.add(r,toggle,hint);
            return;
        }
        c.plate({3,2,w-6,23});
        c.decal(p.pressed==toggle?9:8,10,6);
        for(int i=0;i<3;++i){
            c.line(w-21,8+i,w-16,13+i,hot?cream:sand);
            c.line(w-21,18+i,w-16,13+i,hot?cream:sand);
        }
        p.add({0,0,w,26},toggle,hint);
        for(int i=0;i<10;++i){
            int row=i/columns,col=i%columns;
            cell(p,i,{5+cellW*col,27+step*row,cellW,step});
        }
        c.line(8,h-4,w-9,h-4,ink);
        c.line(8,h-3,w-9,h-3,76);
    }
    void show(FieldWindows& pane,int bottom,bool obstructed){
        if(obstructed && pane.capture!=Dock::Belt){pane.hide(Dock::Belt);return;}
        int z=fieldZoom();
        int top=turnMargin(z),room=(bottom-top-12)*1000/z;
        int cols=room>=472?1:2;
        int step=limit((room-33)/(10/cols),43,51);
        expanded=open();
        int w=expanded?cellW*cols+10:26,h=expanded?step*(10/cols)+33:64;
        int sw=w*z/1000,sh=h*z/1000;
        Rect r{screenW()-sw-3,top+(bottom-top-sh)/2,sw,sh};
        pane.paint(Dock::Belt,r,w,h,[&](Panel& p){paint(p,cols,step);});
    }
};
} // namespace refit
