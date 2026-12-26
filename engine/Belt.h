// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace refit {
// The key bank has its own GNW surface. Nothing behind the empty space
// between the rail, the order strip and the main instruments captures clicks.
struct QuickBelt {
    static constexpr int cellW=58;
    bool expanded=false,folded=false,previewEmpty=false;
    std::array<int,10> visible{};
    int count=0;
    void layout(){
        count=0;
        int mode=option(BeltMode);
        if(mode)folded=previewEmpty=false;
        if(mode==2)return;
        // Keep the original numbers for drawing, actions and drag-and-drop.
        // A bound consumable remains bound even when the pack runs out.
        if(!mode){
            for(int i=0;i<10;++i)if(assignment(player(),i))visible[count++]=i;
            if(count)previewEmpty=false;
            if(folded){count=0;return;}
            if(!previewEmpty)return;
        }
        for(int i=0;i<10;++i)visible[i]=i;
        count=10;
    }
    void toggle(){
        if(!option(BeltMode)){
            // Q is temporary in Auto. Don't silently change the preference
            // to "All 10" when reopening a sparse set of assignments.
            folded=expanded && !previewEmpty;
            previewEmpty=!expanded;
            return;
        }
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
        Str hint=h.title.empty()?tr("Свободный слот","Free slot"):h.title;
        hint+=keys.hint(Slot1+i);
        if(h.pid)hint+=h.count?"   x"+num(h.count):tr("   /   Нет в запасе","   /   Out of stock");
        int cost=quickCost(h);
        hint=priceHint(hint,cost);
        if(!affordable(cost))p.surface.raster.dim(slot.inner(4));
        if(!h.pid && h.skill<0){
            hint+=tr("\nНазначьте предмет из инвентаря","\nAssign an inventory item")+keys.hint(Bag);
            hint+=tr("\nИли перетащите навык","\nOr drag a skill")+keys.hint(Skills);
        }else{
            if(h.count && h.kind==weapon)hint+=tr("\nПКМ  /  Во вторую руку","\nRight-click  /  Other hand");
            if(h.count && h.kind==drug)hint+=active?tr("\nEsc  /  Отменить выбор цели","\nEsc  /  Cancel targeting"):
                tr("\nПКМ  /  Выбрать цель","\nRight-click  /  Choose a target");
            hint+=tr("\nCtrl + ПКМ  /  Убрать","\nCtrl + right-click  /  Clear");
        }
        p.add(slot,cmd,hint);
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
        for(int i=0;i<count;++i){
            int row=i/columns,col=i%columns;
            int indent=columns==2 && i==count-1 && col==0?cellW/2:0;
            cell(p,visible[i],{5+cellW*col+indent,27+step*row,cellW,step});
        }
        c.line(8,h-4,w-9,h-4,ink);
        c.line(8,h-3,w-9,h-3,76);
    }
    void show(FieldWindows& pane,int bottom,bool obstructed){
        if(obstructed && pane.capture!=Dock::Belt){pane.hide(Dock::Belt);return;}
        int z=fieldZoom();
        int top=turnMargin(z),room=(bottom-top-12)*1000/z;
        layout();
        expanded=count!=0;
        int cols=room>=33+43*count?1:2;
        int rows=(count+cols-1)/cols;
        int step=limit((room-33)/std::max(1,rows),43,51);
        int w=expanded?cellW*cols+10:26,h=expanded?step*rows+33:64;
        int sw=w*z/1000,sh=h*z/1000;
        Rect r{screenW()-sw-3,top+(bottom-top-sh)/2,sw,sh};
        pane.paint(Dock::Belt,r,w,h,[&](Panel& p){paint(p,cols,step);});
    }
};
} // namespace refit
