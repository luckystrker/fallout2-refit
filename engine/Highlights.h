// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace refit {
struct HoldOrToggle {
    bool fixed=false,down=false,cancelled=false;
    DWORD at=0;
    void press(DWORD now){if(!down){down=true;cancelled=false;at=now;}}
    void release(DWORD now,int mode){
        if(down && !cancelled && (mode==1 || (mode==2 && now-at<240)))fixed=!fixed;
        down=false;cancelled=false;
    }
    void suspend(){down=false;cancelled=true;}
    bool on(int mode)const{
        return (mode!=0 && fixed) || (mode!=1 && down && !cancelled);
    }
};
Byte markerColor(Kind type){
    if(type>=Kind::Person)return 0;
    static const Byte palette[]={0,green,amber,cream,red,135,soft};
    return palette[limit(option(Option(GroundColor+int(type))),0,6)];
}
struct ObjectEntry {
    ObjectRef ref;
    Kind kind=Kind::Unknown;
    Rect bounds;
    Str title;
    int count=1;
    Byte tint=0;
    int art=0;
    bool searched=false;
    Str display()const{return title+(count>1?"  x"+num(count):Str{});}
};
int mapIcon(Obj* obj){
    if(!obj)return -1;
    if(obj->IsItem()){
        fo::Proto* data=nullptr;
        if(util::GetProto(obj->protoId,&data) && data)return data->item.inventoryFid;
    }
    return obj->artFid;
}
ObjectEntry describeObject(Obj* obj){
    ObjectEntry row;
    row.ref=ObjectRef(obj);row.kind=fieldKind(obj);row.bounds=screenBounds(obj);
    row.title=nameOf(obj);
    if(row.title.empty())row.title=exitTile(obj)?tr("Переход","Exit"):row.kind==Kind::Door?tr("Дверь","Door"):tr("Объект","Object");
    row.count=groundAmount(obj);row.tint=markerColor(row.kind);row.art=mapIcon(obj);
    if(row.kind==Kind::Cache || row.kind==Kind::Body)row.searched=wasSearched(obj);
    return row;
}
struct GroundLabels {
    HoldOrToggle outline;
    std::vector<ObjectEntry> seen;
    std::vector<Rect> occupied;
    DWORD scanned=0;
    int anchor=-1,floor=-1,place=-1,zoom=0,cropX=0,cropY=0;
    bool labels=false,lit=false;
    void reset(){
        outline.suspend();seen.clear();occupied.clear();scanned=0;
        labels=lit=false;anchor=-1;
    }
    void key(unsigned scan,bool pressed){
        bool applies=worldInputAllowed();
        if(!applies){outline.suspend();return;}
        int binding=keys.get(Outline);
        if(!binding)return;
        bool part=scan==(binding&255);
        if(pressed && part && keys.held(Outline))outline.press(nowMs());
        if(pressed && !part && !modifier(scan))outline.cancelled=true;
        if(!pressed && part)outline.release(nowMs(),option(OutlineMode));
    }
    // For a mouse hit scan the visible map independent of the current party's
    // movement radius. Long-range views still require a valid line of sight.
    template<class Callback>void visit(Callback receive){
        if(!lens.live || !inLocation())return;
        for(int t=0;t<40000;++t){
            if(!world::objectTable[t])continue;
            tileObjects(t,[&](Obj* p){
                if(p==player() || p->owner)return;
                if(p->Type()!=fo::OBJ_TYPE_ITEM && p->Type()!=fo::OBJ_TYPE_CRITTER &&
                    p->Type()!=fo::OBJ_TYPE_SCENERY && !exitTile(p))return;
                Rect box=screenBounds(p);
                if(!intersects(box,lens.transform.bounds))return;
                receive(p,box);
            });
        }
    }
    void scan(){
        seen.clear();
        visit([&](Obj* obj,Rect box){
            auto type=fieldKind(obj);
            if(type==Kind::Unknown || type==Kind::Person || (type==Kind::Body && obj->invenSize<=0))return;
            if(!markerColor(type) && !(labels && type==Kind::Loose))return;
            if(!inspectable(obj))return;
            if(type==Kind::Loose)for(auto& old:seen)
                if(old.ref.pid==obj->protoId && old.ref.tile==obj->tile && old.kind==type){
                    old.count+=groundAmount(obj);return;
                }
            seen.push_back(describeObject(obj));
        });
        std::stable_sort(seen.begin(),seen.end(),[&](auto& a,auto& b){
            return game::tile_dist(player()->tile,a.ref.tile)<game::tile_dist(player()->tile,b.ref.tile);
        });
        anchor=world::getInt(FO_VAR_tile_center_tile);place=mapNo();floor=floorNo();zoom=lens.transform.zoom;
        cropX=lens.transform.cropX;cropY=lens.transform.cropY;
        scanned=nowMs();
    }
    std::vector<ObjectRef> hits(int x,int y){
        std::vector<ObjectRef> choices;
        visit([&](Obj* who,Rect rect){
            if(rect.inside(x,y) && spriteHit(who,x,y) && inspectable(who))choices.emplace_back(who);
        });
        return choices;
    }
    Rect findRoom(Rect model,int width,int height,int base,int top){
        int start=limit(model.cx()-width/2,4,screenW()-4-width);
        auto fits=[&](Rect box){
            if(box.y<top || box.bottom()>base-3 || box.x<4 || box.right()>screenW()-4)return false;
            for(auto r:occupied)if(intersects(box,r))return false;
            return true;
        };
        // Search close to the item first. For piles on a single tile, arrange
        // labels into neighboring columns and connect each to its own anchor.
        for(int layer=0;layer<12;++layer){
            int step=height+3;
            for(int side:{0,1,-1,2,-2}){
                int x=start+side*(width+4);
                for(int y:{model.y-8-height-layer*step,model.bottom()+7+layer*step}){
                    Rect r{x,y,width,height};
                    if(fits(r)){occupied.push_back(r.inner(-1));return r;}
                }
            }
        }
        return {};
    }
    void draw(FieldWindows& pane,int bottom){
        auto& panel=pane[Dock::Labels];
        panel.areas.clear();occupied.clear();
        bool nowLit=outline.on(option(OutlineMode)),nowLabels=keys.held(Labels) && !ctrl();
        if(nowLabels!=labels || nowLit!=lit)scanned=0;
        labels=nowLabels;lit=nowLit;
        if(!lens.live || (!lit && !labels) || !worldInputAllowed())return;
        if(!scanned || nowMs()-scanned>=210 || anchor!=world::getInt(FO_VAR_tile_center_tile) ||
            zoom!=lens.transform.zoom || cropX!=lens.transform.cropX || cropY!=lens.transform.cropY ||
            place!=mapNo() || floor!=floorNo())scan();
        bool any=false;
        TextSize scaled(limit(textPercent*fieldZoom()/1000,100,175));
        for(int i=1;i<docks;++i)if(i!=int(Dock::Labels) && pane.exists(Dock(i)))occupied.push_back(pane.box(Dock(i)));
        for(auto* who:party())if(shown(who))occupied.push_back(screenBounds(who).inner(-5));
        combatants([&](Obj* who,int){if(seeActor(who))occupied.push_back(screenBounds(who).inner(-5));});
        for(auto& obj:seen){
            auto* target=obj.ref.find(false);
            if(!target || !inspectable(target))continue;
            bool hot=pane.over==Act{Verb::WorldLabel,obj.ref.id};
            if((lit && obj.tint) || hot)contour(target,hot?cream:obj.tint);
            auto bounds=screenBounds(target);
            if(lit && obj.searched && obj.tint){
                Rect tagBox{bounds.cx()-6,bounds.y-12,13,10};
                auto& c=lens.marks;
                c.fill(tagBox,black);
                c.line(tagBox.x+2,tagBox.y+4,tagBox.x+5,tagBox.y+7,soft);
                c.line(tagBox.x+5,tagBox.y+7,tagBox.x+10,tagBox.y+2,green);
                any=true;
            }
            if(!labels || obj.kind!=Kind::Loose)continue;
            Str title=obj.display();
            int w=limit(widthOf(title)+14,42,std::min(280,screenW()/3));
            Rect place=findRoom(bounds,w,fontHeight()+8,bottom,5);
            if(!place.w)continue;
            auto tone=obj.tint?obj.tint:green;
            lens.marks.line(bounds.cx(),bounds.cy(),place.cx(),place.cy(),hot?cream:olive,true);
            panel.add(place,{Verb::WorldLabel,obj.ref.id},title+tr("    ЛКМ    Взять    ПКМ    Действия","    Click to take    Right-click for actions"));
            any=true;
        }
        // Labels are painted last so no leader line can cut through the text.
        for(auto& spot:panel.areas){
            auto found=std::find_if(seen.begin(),seen.end(),[&](auto& row){return row.ref.id==spot.action.n;});
            if(found!=seen.end())tag(lens.marks,spot.box,found->display(),found->tint?found->tint:green,pane.over==spot.action);
        }
        if(any)lens.painted=lens.dirty=true;
    }
};
} // namespace refit
