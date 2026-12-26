// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace refit {
struct WorldChoice {
    Interaction code;
    Str text,why;
    int icon=253;
    bool enabled=true;
};
// A wardrobe has a map frame, but often no inventory picture. Use the
// clicked frame (including orientation and open doors) for scenery and
// containers. Only portable items need a larger inventory illustration.
const Frame& objectPicture(Obj* obj,Kind type){
    if(type==Kind::Loose && obj->IsItem()){
        fo::Proto* proto=nullptr;
        if(util::GetProto(obj->protoId,&proto) && proto){
            int fid=proto->item.inventoryFid;
            if((unsigned(fid)>>24)==7){
                auto& picture=sprites.get(fid);
                if(picture.width>1 && picture.height>1 && !picture.data.empty())return picture;
            }
        }
    }
    return actorFrame(obj);
}
void stampObject(Canvas& c,Rect area,Obj* obj,Kind type){
    auto& f=objectPicture(obj,type);
    if(!f.width || !f.height || f.data.empty())return;
    int scale=std::min({(area.w-2)*1000/f.width,(area.h-2)*1000/f.height,2000});
    int w=std::max(1,f.width*scale/1000),h=std::max(1,f.height*scale/1000);
    int x=area.cx()-w/2,y=area.cy()-h/2;
    // Add a narrow rim so dark furniture reads against a metal key.
    auto sample=[&](int i,int j)->Byte{
        if(i<0 || j<0 || i>=w || j>=h)return 0;
        return f.data[((2*j+1)*f.height/(2*h))*f.width+(2*i+1)*f.width/(2*w)];
    };
    for(int j=-1;j<=h;++j)for(int i=-1;i<=w;++i){
        Byte v=sample(i,j);
        if(v)c.pixel(x+i,y+j,v);
        else if(sample(i+1,j) || sample(i,j+1))c.pixel(x+i,y+j,olive);
        else if(sample(i-1,j) || sample(i,j-1))c.pixel(x+i,y+j,black);
    }
}
// In the modern and custom profiles a single object should take no more
// clicks than overlapping objects. Leave the original movement-to-action
// cursor change in combat and for the classic layout.
bool directObjectMenu(){return keys.profile!=1 && !inFight();}
struct ObjectMenu {
    GroundLabels labels;
    std::vector<ObjectRef> list;
    std::vector<WorldChoice> actions;
    int left=0,top=0,page=0,focus=-1,skillPage=0;
    bool skills=false;
    bool open()const{return !list.empty();}
    void clear(FieldWindows& windows){
        list.clear();actions.clear();skills=false;focus=-1;page=skillPage=0;
        windows.hide(Dock::Menu);windows.changed=true;
    }
    void reset(FieldWindows& p){
        clear(p);labels.reset();p[Dock::Labels].areas.clear();
    }
    bool back(FieldWindows& p){
        if(!open())return false;
        if(skills){skills=false;skillPage=0;}
        else if(focus>=0 && list.size()>1)focus=-1;
        else clear(p);
        p.changed=true;return true;
    }
    Obj* target()const{return unsigned(focus)<list.size()?list[focus].find():nullptr;}
    void start(FieldWindows& p,std::vector<ObjectRef> rows,int x,int y){
        clear(p);left=x+8;top=y-22;
        list=std::move(rows);focus=list.size()==1?0:-1;
        for(auto i:{Dock::Member,Dock::Orders})p.hide(i);
        p.tip.clear();p.tooltip.destroy();
    }
    bool press(FieldWindows& p,bool right){
        labels.outline.cancelled=true;
        if(p.hover==Dock::Menu || p.hover==Dock::Labels)return false;
        if(open()){clear(p);return true;}
        if(!right || p.hover!=Dock::None || !insideMap(p.x,p.y) || p.capture!=Dock::None ||
            world::gmouse_3d_current_mode>=2 || !worldInputAllowed())return false;
        auto rows=labels.hits(p.x,p.y);
        // A right click on empty ground still changes the original mouse mode.
        if(rows.empty())return false;
        if(rows.size()==1 && world::gmouse_3d_current_mode==0 && !directObjectMenu() && !alt())return false;
        start(p,std::move(rows),p.x,p.y);
        return true;
    }
    void choices(Obj* obj){
        actions.clear();
        auto type=fieldKind(obj);
        bool locked=(type==Kind::Door || type==Kind::Cache) && !exitTile(obj) && game::obj_is_locked(obj);
        auto* match=locked?carriedKey(player(),obj):nullptr;
        auto add=[&](Interaction code,const Str& label,int icon,bool ok=true,Str tip={}){
            actions.push_back({code,label,tip,icon,ok});
        };
        if(type==Kind::Loose)add(Interaction::Pick,tr("Взять","Take"),261,pickupAllowed(obj),
            pickupAllowed(obj)?tr("Подойти и взять","Walk over and pick up"):tr("Недостаточно места или веса","Not enough room or capacity"));
        if(type==Kind::Body)add(Interaction::Loot,tr("Обыскать","Loot"),261);
        if(type==Kind::Person && !inFight() && game::obj_action_can_talk_to(obj))add(Interaction::Talk,tr("Поговорить","Talk"),263);
        if(type==Kind::Machine || type==Kind::Passage)add(Interaction::Open,tr("Использовать","Use"),259);
        if((type==Kind::Door && !exitTile(obj)) || type==Kind::Cache){
            if(match && option(AutoKeys))add(Interaction::Key,tr("Открыть ключом","Unlock with key"),259,true,nameOf(match));
            else{
                add(Interaction::Open,type==Kind::Cache?tr("Обыскать","Loot"):game::obj_is_open(obj)?tr("Закрыть","Close"):tr("Открыть","Open"),259);
                if(match)add(Interaction::Key,tr("Применить ключ","Use key"),259,true,nameOf(match));
            }
            if(locked)add(Interaction::Lock,tr("Взлом    ","Lockpick    ")+num(game::skill_level(player(),skillIds[1]))+"%",257);
        }
        add(Interaction::Look,tr("Осмотреть","Examine"),255);
        if(!exitTile(obj)){
            add(Interaction::Item,tr("Применить предмет","Use item on"),261,affordable(inventoryCost()),priceHint(tr("Выбрать в инвентаре","Select an item from inventory"),inventoryCost()));
            add(Interaction::Skills,tr("Навыки","Skills"),257);
        }
    }
    void draw(Panel& p,Obj* obj,int visible){
        auto& c=p.surface.raster;int w=c.w;
        c.body({0,0,w,c.h});
        Str name=skills?tr("НАВЫКИ","SKILLS"):obj?nameOf(obj):tr("ОБЪЕКТЫ","OBJECTS");
        if(name.empty())name=tr("ДЕЙСТВИЯ","ACTIONS");
        bool child=skills || (focus>=0 && list.size()>1);
        {TextSize fit(100);
            p.header({12,11,w-55,29},name);
            p.keycap({w-42,11,29,29},{child?Verb::WorldBack:Verb::WorldExit},child?"<":"X",child?tr("Назад","Back"):tr("Закрыть","Close"));
        }
        int y=44;
        if(focus<0){
            page=limit(page,0,std::max(0,int(list.size())-visible));
            for(int j=0;j<visible;++j,y+=32){
                auto* who=list[j+page].find();if(!who)continue;
                auto row=describeObject(who);
                Rect r{13,y,w-26,31};Act a{Verb::WorldTarget,j+page};
                p.keycap(r,a,"",row.title);
                stampObject(c,{r.x+6,r.y+2,38,27},who,row.kind);
                c.text({r.x+50,r.y,w-91,30},row.display(),p.over==a?cream:brass,0,true);
                if(row.searched)c.decal(83,r.right()-12,r.y+13);
            }
            if(int(list.size())>visible){
                p.keycap({14,y,29,23},{Verb::WorldPage,-1},"<",tr("Выше","Up"),false,page>0);
                c.text({44,y,w-88,23},statsPair(page+visible,int(list.size())),cream,1,true);
                p.keycap({w-44,y,29,23},{Verb::WorldPage,1},">",tr("Ниже","Down"),false,page+visible<int(list.size()));
            }
        }else if(skills){
            skillPage=limit(skillPage,0,std::max(0,7-visible));
            for(int i=1+skillPage;i<=visible+skillPage;++i,y+=38){
                Act a{Verb::WorldSkill,i};
                p.keycap({13,y,w-26,37},a,"",skillTitle(i)+keys.hint(Skill1+i));
                stampSkill(c,{17,y+2,32,32},i);
                c.text({56,y,w-139,37},skillTitle(i),p.over==a?cream:brass,0,true);
                c.text({w-77,y,51,37},num(game::skill_level(player(),skillIds[i]))+"%",green,2,true);
            }
        }else{
            for(int i=0;i<int(actions.size());++i,y+=32){
                auto& a=actions[i];
                bool lock=a.code==Interaction::Lock;
                p.action({13,y,w-26,31},{Verb::WorldAction,i},a.text,lock?0:a.icon,a.why,a.enabled);
                if(lock)stampSkill(c,{17,y+1,28,28},1);
            }
        }
    }
    void show(FieldWindows& p,int bottom){
        if(!open())return;
        if(!worldInputAllowed() || !lens.live){clear(p);return;}
        auto* obj=target();
        if(focus>=0 && !obj){clear(p);return;}
        int w=283;
        if(obj && !skills)choices(obj);
        int count=!obj?int(list.size()):skills?7:int(actions.size());
        int visible=std::min(count,7);
        int h=60+visible*(skills?38:32)+(visible<count?24:0);
        int z=std::min(fieldZoom(),(bottom-8)*1000/h);
        Rect at{limit(left,4,screenW()-w*z/1000-4),limit(top,4,bottom-h*z/1000-4),w*z/1000,h*z/1000};
        TextSize fit(std::min(textPercent,115));
        p.paint(Dock::Menu,at,w,h,[&](Panel& l){draw(l,obj,visible);});
    }
    bool action(FieldWindows& p,Gesture g){
        auto a=g.a;
        if(a.v<Verb::WorldLabel || a.v>Verb::WorldExit)return false;
        if(g.drag)return true;
        if(a.v==Verb::WorldLabel){
            for(auto& row:labels.seen)if(row.ref.id==a.n){
                if(auto* it=row.ref.find()){
                    if(g.right)start(p,{row.ref},p.x,p.y);
                    else interact(it,Interaction::Pick);
                }
                break;
            }
            return true;
        }
        if(a.v==Verb::WorldBack){back(p);return true;}
        if(a.v==Verb::WorldExit){clear(p);return true;}
        if(a.v==Verb::WorldTarget){focus=a.n;return true;}
        if(a.v==Verb::WorldPage){page+=a.n;return true;}
        auto* item=target();
        if(!item){clear(p);return true;}
        if(a.v==Verb::WorldSkill){clear(p);interact(item,Interaction::Skills,a.n);}
        else if(a.v==Verb::WorldAction && unsigned(a.n)<actions.size()){
            auto opt=actions[a.n];
            if(!opt.enabled)return true;
            if(opt.code==Interaction::Skills)skills=true;
            else{clear(p);interact(item,opt.code);}
        }
        return true;
    }
    void paintOnMap(FieldWindows& p,int bottom){
        labels.draw(p,bottom);
        if(!open())return;
        if(p.over.v==Verb::WorldTarget && unsigned(p.over.n)<list.size()){
            if(auto* obj=list[p.over.n].find())contour(obj,cream);
        }else if(auto* obj=target())contour(obj,cream);
    }
};
ObjectMenu objectsMenu;
} // namespace refit
