// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace refit {
struct SaveView final:View {
    bool writing=false,picking=false,finished=false;
    int run=0,group=0,tab=0,selected=0,first=0,choice=0,stage=0;
    static constexpr int rows=7;
    std::vector<int> runs,items;
    Str description;
    Rect list{},card{};
    int source()const override{return int(world::lsgwin);}
    bool available()const override{return picking && source()>0 && lookup(source());}
    bool editing()const override{return stage==1;}
    bool modal()const override{return true;}
    Rect layout()const override{return {0,0,screenW()<1080?794:1036,584};}
    void prepare(bool save,int currentRun) {
        *this=SaveView{};
        writing=save;run=currentRun;picking=true;
        if(writing){
            if(run>0)runs.push_back(run);
            tab=Manual;
            collect();
            return;
        }
        // A new character or a loaded pre-Refit slot gets a run number in
        // memory before its first save. Never show that as an empty campaign.
        if(catalogue.latest(run))runs.push_back(run);
        for(auto& s:catalogue.slots)
            if(s.run>0 && std::find(runs.begin(),runs.end(),s.run)==runs.end())runs.push_back(s.run);
        auto* last=catalogue.latest(run)?nullptr:catalogue.resume();
        if(last){
            if(last->kind==Legacy)tab=Legacy;
            else group=int(std::find(runs.begin(),runs.end(),last->run)-runs.begin());
        }
        collect();
        // Return to the old slot the player just loaded, including when it
        // is on a later page of the legacy list.
        if(last && tab==Legacy){
            auto it=std::find(items.begin(),items.end(),last->number);
            if(it!=items.end())change(int(it-items.begin()));
        }
    }
    void collect() {
        items.clear();first=selected=stage=0;description.clear();
        if(writing)items.push_back(0);
        int chosen=group<int(runs.size())?runs[group]:0;
        for(auto& s:catalogue.slots){
            if(tab==Legacy){if(s.kind==Legacy)items.push_back(s.number);continue;}
            if(!chosen || chosen!=s.run || s.kind==Legacy)continue;
            if(writing && !s.canReplace(run,Manual))continue;
            if(!tab || s.kind==tab)items.push_back(s.number);
        }
    }
    void cycle(int n){
        if(runs.empty() || writing || (runs.size()==1 && tab!=Legacy))return;
        group=(group+n+int(runs.size()))%int(runs.size());
        if(tab==Legacy)tab=0;
        collect();
    }
    void change(int n) {
        if(items.empty())return;
        selected=limit(selected+n,0,int(items.size())-1);
        first=limit(first,selected-rows+1,selected);
        first=limit(first,0,int(items.size())-rows);
    }
    int number()const{return items.empty()?0:items[selected];}
    void accept(){
        if(items.empty())return;
        if(writing){
            if(!stage){stage=1;auto* s=catalogue.get(number());description=s?s->comment:"";ui.editor.focus(description,true);return;}
            if(stage==1 && number()>0){stage=2;return;}
            choice=number()?number():catalogue.next(run,Manual);
            if(!choice){stage=0;ui.message(tr("Нет свободной ячейки","No empty slots"));return;}
            if(description.empty())description=tr("Сохранение ","Save Game ")+num(choice);
        }else choice=number();
        finished=choice>0;
    }
    void cancel(){if(stage){--stage;return;}finished=true;choice=0;}
    void close()override{cancel();ui.lock=false;}
    void init()override{
        auto& c=ui.background;
        int left=c.w<900?358:493;
        list={43,123,left-48,343};card={left+53,62,c.w-left-98,255};
        c.panel(237,{0,0,640,480},{0,0,c.w,c.h},23,19);
        c.part(237,{340,390,64,72},{20,15,c.w-41,c.h-32},false,true);
        c.panel(237,{13,16,301,459},{20,20,left,c.h-46},30,36,false);
        c.fill({40,57,left-42,c.h-117},228);
        c.plate({48,24,left-56,26});
        c.panel(237,{335,32,284,184},{card.x-17,card.y-39,card.w+34,card.h+54},16,15);
        c.panel(237,{337,222,279,165},{card.x-16,330,card.w+32,174},32,21);
        c.glass({card.x-1,345,card.w+2,145});
        c.slit({card.x-1,33,card.w+2,23});
        c.panel(237,{360,54,234,142},{card.x,card.y,card.w,card.h},5,5,false);
    }
    void draw()override;
    void key(Event e)override{
        if(finished)return;
        int k=e.code;
        if(k==DIK_ESCAPE){cancel();return;}
        if(k==DIK_RETURN){accept();return;}
        if(stage==1) {
            if(k==DIK_TAB)ui.english=!ui.english;
            else ui.editor.key(description,e,ui.english,29);
            return;
        }
        if(stage)return;
        if(k==DIK_UP || k==DIK_DOWN)change(k==DIK_UP?-1:1);
        if(k==DIK_PGUP || k==DIK_PGDN)change(k==DIK_PGUP?-rows:rows);
        if(k==DIK_HOME || k==DIK_END)change(k==DIK_HOME?-1000:1000);
        if(k==DIK_LEFT || k==DIK_RIGHT)cycle(k==DIK_LEFT?-1:1);
        if(k==DIK_TAB && !writing && !runs.empty()){tab=(tab+(e.shift?4:1))%5;collect();}
    }
    void scroll(Act,int n)override{if(!stage)change(n);}
    void click(Act a,Event e,bool twice)override{
        if(finished)return;
        if(e.code || a.v==Verb::Cancel){cancel();return;}
        if(a.v==Verb::Confirm){accept();return;}
        if(stage==1 && a.v==Verb::Language)ui.english=!ui.english;
        if(stage==1 && a.v==Verb::Find)ui.editor.point(description,0,e.x,true,e.shift);
        if(stage)return;
        if(a.v==Verb::Group && !writing && !runs.empty()){tab=a.n;collect();}
        if(a.v==Verb::Select){selected=a.n;if(twice)accept();}
        if(a.v==Verb::Source)cycle(a.n);
        if(a.v==Verb::Prev || a.v==Verb::Next)change(a.v==Verb::Prev?-rows:rows);
    }
};
SaveView saveView;
void SaveView::draw(){
    auto& c=canvas();
    int x=list.x,y=list.y,w=list.w;
    c.text({x,24,w,26},writing?tr("СОХРАНЕНИЕ","SAVE GAME"):tr("ЗАГРУЗКА","LOAD GAME"),cream,1,true);
    bool noSaves=!writing && catalogue.slots.empty();
    Str title=noSaves?"":tab==Legacy?tr("Старые сохранения","Old saves"):tr("Текущее прохождение","Current game");
    if(tab!=Legacy && !writing && group<int(runs.size())){
        auto* mostRecent=catalogue.latest(runs[group]);
        title=(mostRecent?mostRecent->name:tr("Прохождение","Playthrough"))+(runs.size()>1?"    "+num(group+1)+" / "+num(int(runs.size())):Str{});
    }
    if(!writing && !runs.empty() && (runs.size()>1 || tab==Legacy)){
        tubeKey({x,59,31,24},{Verb::Source,-1},"<",false,tr("Предыдущее прохождение","Previous playthrough"));
        tubeKey({x+w-31,59,31,24},{Verb::Source,1},">",false,tr("Следующее прохождение","Next playthrough"));
    }
    c.text({x+32,59,w-64,24},title,soft,1);
    if(!writing && !runs.empty()){
        int sizes[]={12,22,24,15,27},pivot=x,left=100;
        for(int i=0;i<5;++i) {
            int width=(x+w-pivot)*sizes[i]/left;
            tubeKey({pivot,88,width-2,25},{Verb::Group,i},i==Legacy?tr("Старые","Old"):saveKinds[i],tab==i,saveKinds[i]);
            pivot+=width;left-=sizes[i];
        }
    }else if(writing)c.text({x,87,w,26},tr("Ручные сохранения","Manual saves"),olive,1);
    else if(!noSaves)c.text({x,87,w,26},tr("Защищены от автозамены","Protected from automatic overwrite"),olive,1,true);
    for(int i=0;i<rows && first+i<int(items.size());++i){
        int idx=first+i;
        Rect r{x,y+49*i,w,46};
        Act a{Verb::Select,idx};
        bool on=selected==idx,hot=a==ui.over;
        auto* s=catalogue.get(items[idx]);
        currentRow(r,on,hot);
        if(!s){
            c.text({x+12,r.y,w-24,46},tr("+   Новое сохранение","+   New save"),green);
            ui.add(r,a,tr("Сохранить в свободной ячейке","Save in an empty slot"));continue;
        }
        c.text({x+9,r.y+3,w-71,21},s->title(),on || hot?green:soft);
        c.text({x+w-60,r.y+3,50,21},num(s->number),amber,2);
        c.text({x+9,r.y+23,w-151,19},s->name,olive);
        c.text({x+w-149,r.y+23,139,19},savedAt(s->stamp),olive,2);
        ui.add(r,a,s->title()+"   "+s->location);
    }
    if(items.empty()){
        c.text({x,y+102,w,42},noSaves?tr("Сохранений пока нет","No saved games yet"):
              tr("В этой категории пусто","No saves in this category"),olive,1);
    }else pageDirections({x,y+353,w,27},first,rows,int(items.size()));
    Str hint=items.empty()?tr("Esc  Назад","Esc  Back"):tr("Enter  Выбрать       Esc  Назад","Enter  Select       Esc  Back");
    c.text({x,y+385,w,24},ui.status.empty()?hint:ui.status,olive,1,true);
    auto* selectedSave=catalogue.get(number());
    Rect photo=card.inner(6);
    c.fill(photo,ink);
    if(selectedSave){
        auto& s=*selectedSave;
        int fh=std::min(photo.h,photo.w*133/224);
        int fw=fh*224/133;
        c.patch(s.thumb,{0,0,224,133},{photo.cx()-fw/2,photo.cy()-fh/2,fw,fh});
    }else c.fit(artBase+239,photo,150);
    c.text({card.x,33,card.w,23},selectedSave?selectedSave->title():writing?tr("Новая запись","New save"):tr("Нет снимка","No preview"),green,1);
    if(selectedSave || writing){
        Clock now;now.read();
        auto* s=selectedSave;
        Str name=s?s->name:player()?label(game::critter_name(player())):"";
        int level=s?s->level:int(world::Level_pc);
        if(level)name+=tr("   /   Ур. ","   /   Lvl ")+num(level);
        Clock t=s?s->clock:now;
        int x0=card.x+22,w0=card.w-44;
        c.text({x0,355,w0,23},name,green,1);
        c.text({x0,378,w0,22},s?s->location:areaName(currentArea()),soft,1);
        c.text({x0,403,w0,22},tr("В игре    ","Game date    ")+t.date()+"    "+t.time(),soft,1);
        if(s)c.text({x0,427,w0,22},tr("Записано    ","Saved    ")+savedAt(s->stamp),soft,1);
        if(s && s->seconds>=0)c.text({x0,451,w0,22}, tr("Время в игре    ","Play time    ")+playTime(s->seconds),olive,1);
        else if(s && s->kind==Legacy)c.text({x0,451,w0,22},tr("Старое сохранение","Old save"),olive,1);
    }else{
        Str where=!noSaves?tr("Фильтр записей","Save filter"):
                  run>0?tr("В игровом мире","In the game world"):tr("В главном меню","At the main menu");
        Str action=!noSaves?tr("Сменить категорию   [Tab]","Change category   [Tab]"):
                   run>0?tr("Сохранить игру","Save Game")+keys.hint(Save):
                         tr("Новая игра","New Game")+Str("   [N]");
        c.text({card.x+14,378,card.w-28,28},where,olive,1,true);
        c.text({card.x+14,411,card.w-28,28},action,soft,1,true);
    }
    int right=card.x+card.w;
    ui.keycap({card.x-6,516,card.w/3+2,39},{Verb::Cancel},tr("Отмена","Cancel"),tr("Назад   [Esc]","Back   [Esc]"));
    ui.push({card.x+card.w/3+4,516,right-card.x-card.w/3,39},{Verb::Confirm},writing?tr("Сохранить","Save"):tr("Загрузить","Load"),
        items.empty()?tr("Нет записей для загрузки","No saves to load"):tr("Выбрать запись   [Enter]","Select save   [Enter]"),!items.empty());
    if(!stage)return;
    ui.areas.clear();
    c.dim({0,0,c.w,c.h});
    Rect box{c.w/2-226,c.h/2-74,452,148};
    c.panel(238,{0,0,290,85},box,18,19,false);
    c.part(238,{24,5,230,21},box.inner(12),false,true);
    c.text({box.x+14,box.y+10,424,26},stage==1?tr("Название сохранения","Save name"):tr("Заменить запись в ячейке ","Overwrite save in slot ")+num(number())+"?",cream,1,true);
    c.slit({box.x+21,box.y+47,stage==1?350:410,30});
    if(stage==1){
        ui.editor.draw(c,{box.x+27,box.y+47,334,30},description,true,0,green);
        ui.add({box.x+21,box.y+47,350,30},{Verb::Find});
    }else c.text({box.x+27,box.y+47,397,30},selectedSave->title(),green);
    if(stage==1)ui.keycap({box.x+376,box.y+45,54,34},{Verb::Language},ui.english?"EN":tr("РУ","RU"),tr("Сменить раскладку   [Tab]","Switch layout   [Tab]"));
    ui.keycap({box.x+18,box.y+96,185,36},{Verb::Cancel},tr("Отмена","Cancel"));
    ui.keycap({box.x+213,box.y+96,219,36},{Verb::Confirm},stage==1?tr("Сохранить","Save"):tr("Заменить","Overwrite"));
}
} // namespace refit
