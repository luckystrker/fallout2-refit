// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace refit {
// "Use backpack on" is its own native inventory mode. Keep the selected
// target through filtering and submit to Fallout only after the input poll.
struct UseOn final:View {
    Obj* subject=nullptr;
    Row pending;
    bool armed=false,skip=false,quit=false;
    int targetId=0,info=0,pages=0;
    Rect layout()const override{return {0,0,792,screenH()>=535?526:466};}
    int source()const override{return world::i_wid;}
    bool editing()const override{return bag.edit>=0;}
    bool available()const override{
        return armed && subject && lookup(source()) && player() &&
               world::inven_dude==player() && !world::curr_stack;
    }
    void init()override{
        auto& c=ui.background;
        bag.init();pending={};quit=false;info=0;targetId=subject->id;
        refresh();
        c.body({0,0,c.w,c.h});
        c.panel(48,{279,26,185,223},{451,50,326,c.h-111},27,20,false);
        c.metal({14,51,436,85});
        c.glass({14,135,436,c.h-194});
        c.part(114,{160,158,7,142},{447,22,7,c.h-43},false,true);
    }
    void leave()override{bag=Inventory{};}
    int lines()const{return canvas().h>=520?9:7;}
    void refresh(){
        auto& list=bag.list[0];list.rows.clear();
        list.add(list.resolve(player()));list.finish(lines());
    }
    void close()override{quit=true;}
    void back(){
        auto& list=bag.list[0];
        if(bag.edit>=0)bag.edit=-1;
        else if(!list.path.empty()){list.path.pop_back();list.clearFilters();info=0;}
        else closeScreen();
    }
    bool enough()const{return !inFight() || (player() && player()->critter.movePoints>=2);}
    void choose(){
        if(pending.it)return;
        auto row=bag.selected();
        if(!row.valid())return;
        if(row.kind==container){
            auto& list=bag.list[0];
            if(list.path.size()>=9){ui.message(tr("Слишком много вложенных контейнеров.","Too many nested containers."));return;}
            list.path.push_back({row.id,row.pid});
            list.clearFilters();info=0;bag.edit=-1;return;
        }
        if(!enough()){ui.message(tr("Для применения нужны 2 ОД.","Using an item costs 2 AP."));return;}
        pending=row;clickSound();
    }
    long deliver(Obj* originalTarget){
        if(quit || world::game_user_wants_to_quit)return 27;
        if(!pending.it)return -1;
        Row pick=pending;pending={};
        Obj* who=player();
        if(subject!=originalTarget || !subject || subject->id!=targetId || !who)return 27;
        if(bag.list[0].resolve(who)!=pick.bag || !pick.valid() || (pick.it->flags&(wornMask|1))){
            ui.message(tr("Предмет больше недоступен.","Item no longer available."));return -1;
        }
        if(!enough()){ui.message(tr("Не хватает ОД.","Not enough AP."));return -1;}
        bool combat=inFight();
        // Mirror use_inventory_on_ for the installed 1.02d version. The action
        // checks range, scripts, animation and the target. Failed uses are free.
        armed=false;
        long result=game::action_use_an_item_on_object(who,subject,pick.it);
        if(combat && result!=-1 && player()==who){
            who->critter.movePoints=std::max(0L,who->critter.movePoints-2);
            game::intface_update_move_points(who->critter.movePoints,world::combat_free_move);
        }
        return 27;
    }
    void scroll(Act hit,int delta)override{
        if(hit.v==Verb::Inspect)info=limit(info+delta,0,pages);
        else{
            auto& list=bag.list[0];
            list.start=limit(list.start+delta,0,std::max(0,int(list.rows.size())-lines()));
            list.select(list.cursor+delta,lines());info=0;
        }
    }
    void click(Act act,Event e,bool twice)override{
        switch(act.v){
        case Verb::Select:
            bag.edit=-1;bag.list[0].select(act.n,lines());info=0;
            if(twice && !e.code)choose();break;
        case Verb::Back:back();break;
        case Verb::Confirm:if(!e.code)choose();break;
        case Verb::Prev:case Verb::Next:scroll({Verb::Inspect},act.v==Verb::Next?1:-1);break;
        case Verb::Find:case Verb::Language:case Verb::Clear:case Verb::Filter:
        case Verb::Sort:case Verb::Direction:case Verb::Show:itemClick(act,e,false);info=0;break;
        default:bag.edit=-1;break;
        }
    }
    void key(Event e)override{
        int k=e.code;auto& list=bag.list[0];
        if(k==DIK_ESCAPE){back();return;}
        if(bag.edit>=0 || (k==DIK_F && e.ctrl) || (k>=DIK_1 && k<=DIK_7)){
            itemKey(e);info=0;return;
        }
        if(k==DIK_RETURN){choose();return;}
        if(k==DIK_BACK){back();return;}
        int n=int(list.rows.size());
        if(k==DIK_HOME || k==DIK_END)list.select(k==DIK_HOME?0:n-1,lines());
        if(k==DIK_UP || k==DIK_DOWN)list.select(list.cursor+(k==DIK_UP?-1:1),lines());
        if(k==DIK_PRIOR || k==DIK_NEXT)list.select(list.cursor+(k==DIK_PRIOR?-1:1)*lines(),lines());
        info=0;
    }
    void draw()override{
        refresh();
        auto& c=canvas();
        auto& list=bag.list[0];
        auto row=bag.selected();
        bool nested=!list.path.empty();
        if(nested)ui.keycap({18,18,66,28},{Verb::Back},tr("Назад","Back"));
        int x=nested?86:18;
        ui.header({x,17,446-x,31},nested?nameOf(list.resolve(player())):tr("Применить предмет","Use item"));
        ui.header({455,17,318,31},nameOf(subject));
        listControls({22,54,420,79},0);
        listRowsView({14,135,436,c.h-194},0,lines());
        Rect monitor={478,73,271,c.h-164};
        ui.add(monitor,{Verb::Inspect},tr("Колесо прокручивает описание","Use the wheel to scroll the description"));
        if(row.it){
            int h=std::min(105,monitor.h/3);
            itemIcon(row,{monitor.x+10,monitor.y,monitor.w-20,h},155);
            int y=monitor.y+h+5;
            auto title=wrap(row.title,monitor.w-4);
            for(int n=0;n<std::min(2,int(title.size()));++n){
                c.text({monitor.x,y,monitor.w,20},title[n],green,1);
                y+=20;
            }
            c.line(monitor.x,y+4,monitor.right(),y+4,olive,true);y+=13;
            int step=fontHeight()+4;
            auto body=wrap(protoName(row.pid,1),monitor.w-2);
            int room=std::max(1,(monitor.bottom()-y-24)/step);
            pages=std::max(0,int(body.size())-room);
            info=limit(info,0,pages);
            for(int j=0;j<room && j+info<int(body.size());++j)
                c.text({monitor.x,y+step*j,monitor.w,step},body[j+info],soft);
            int by=monitor.bottom()-19;
            if(pages){
                tubeKey({monitor.x,by,26,23},{Verb::Prev},"<",false,tr("Выше","Up"),info>0);
                tubeKey({monitor.right()-26,by,26,23},{Verb::Next},">",false,tr("Ниже","Down"),info<pages);
            }
            c.text({monitor.x+30,by,monitor.w-60,23},tr("В рюкзаке   ","In pack   ")+num(row.qty),brass,1);
        }else c.text(monitor,tr("Выберите предмет","Select an item"),olive,1);
        int bottom=c.h-51;
        ui.keycap({18,bottom,122,33},{Verb::Close},tr("Отмена","Cancel"),"Esc");
        c.slit({145,bottom,300,33});
        Str cost=inFight()?tr("   /   2 ОД","   /   2 AP"):"";
        Str left=inFight()?nameOf(player())+"   /   "+num(player()->critter.movePoints)+tr(" ОД"," AP"):nameOf(player());
        c.text({153,bottom,284,33},ui.status.empty()?left:ui.status,ui.status.empty()?green:amber,1);
        bool open=row.it && row.kind==container;
        ui.push({455,bottom,319,33},{Verb::Confirm},open?tr("Открыть","Open"):tr("Применить","Use")+cost,
                !open && !enough()?tr("Для применения нужны 2 ОД.","Using an item costs 2 AP."):tr("Enter или двойной щелчок","Enter or double-click"),row.it && (open || enough()));
    }
};
UseOn useOn;
#ifndef REFIT_PREVIEW
long __stdcall useOnInput(Obj* target){
    if(!enabled || useOn.skip || deck.off || inFrame || !target || !(sfall::GetLoopFlags()&sfall::INTFACEUSE))
        return game::get_input();
    useOn.subject=target;useOn.armed=true;
    long input=game::get_input();
    if(current!=&useOn){useOn.armed=false;return input;}
    return useOn.deliver(target);
}
static __declspec(naked) void useOnPoll(){
    __asm {
        push ecx
        push edx
        push esi
        call useOnInput
        pop edx
        pop ecx
        retn
    }
}
void installUseOn(){
    if(atCall(0x471846,fo::funcoffs::get_input_))sfall::HookCall(0x471846,useOnPoll);
}
#endif
} // namespace refit
