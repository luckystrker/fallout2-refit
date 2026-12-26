// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace refit {
struct PipView final:View {
    int tab=0;
    bool waiting=false;
    DWORD lastClock=0;
    Journal journal;
    Archives archive;
    Atlas maps;
    Rect display;
    int source()const override{return int(world::pip_win);}
    bool available()const override{return lookup(source())!=nullptr;}
    bool editing()const override{return tab==0 && journal.editing;}
    Rect layout()const override{return {0,0,screenW()<1030?792:1024,560};}
    void switchTo(int n) {
        tab=limit(n,0,3);
        journal.editing=false;
        if (tab==1 && maps.file.empty())maps.init();
        if (tab==2 && archive.records.empty())archive.init();
        ui.dirty=true;
    }
    void init() override {
        journal=Journal{};maps=Atlas{};archive=Archives{};waiting=false;
        quests.scan(true);
        switchTo(requestedRest?3:0);requestedRest=false;
        auto& b=ui.background;
        b.reset(canvas().w,canvas().h);
        b.part(127,{0,0,221,318},{0,0,221,318});
        b.panel(127,{0,318,221,162},{0,318,221,b.h-318},32,21,false);
        // Replace the old labelled switch plate, retaining its wiring.
        b.metal({37,322,137,b.h-327});
        terminalFrame(b,{219,0,b.w-219,b.h});
        b.part(127,{213,318,37,162},{213,318,37,b.h-318},true);
        display={260,48,b.w-300,b.h-93};
    }
    void housing() {
        auto& c=canvas();
        Clock t;t.read();
        counter(c,20,17,t.day,2);counter(c,83,17,t.year,4);
        c.part(129,{0,15*(limit(t.month,1,12)-1),29,14},{46,18,29,14});
        counter(c,155,17,(t.minutes/60)*100+t.minutes%60,4);
        c.decal(ui.pressed.v==Verb::Page && ui.pressed.n==3?131:132,124,12);
        ui.add({119,6,80,35},{Verb::Page,3},"Будильник и ожидание"+keys.hint(Wait));
        static const char* names[]={"ЖУРНАЛ","КАРТЫ","АРХИВ","ОЖИДАНИЕ","ВЫХОД"};
        for(int i=0;i<5;i++) {
            int y=331+i*43;
            Act act{i==4?Verb::Close:Verb::Page,i};
            bool lit=tab==i;
            c.plate({41,y,131,36});
            c.decal(ui.pressed==act?9:8,49,y+9);
            c.text({68,y,97,35},names[i],lit?green:act==ui.over?cream:brass,1,true);
            if (i==0 && quests.unread)c.decal(84,49,y+3);
            ui.add({41,y,131,36},act,i==4?"Закрыть"+keys.closeHint(Pip):names[i]+keys.hint(i==3?Wait:NoCommand));
        }
    }
    bool canWait()const{return game::critter_can_obj_dude_rest()!=0 && !inFight();}
    int restCount()const{return party().size()>1 && game::partyMemberMaxHealingNeeded()>0?14:13;}
    void drawRest() {
        auto r=display;auto& c=canvas();
        auto* p=player();
        bool allowed=canWait();
        Clock t;t.read();
        {
            Font f(103);
            c.text({r.x,r.y,r.w,28},"БУДИЛЬНИК",green,1);
        }
        c.text({r.x,r.y+37,r.w,24},t.date()+"     "+t.time()+"     ОЗ  "+statsPair(p->critter.health,stat(p,7)),soft,1);
        c.line(r.x,r.y+70,r.right(),r.y+70,88,true);
        const char* labels[]={"10 минут","30 минут","1 час","2 часа","3 часа","4 часа","5 часов","6 часов",
            "До утра","До полудня","До вечера","До полуночи","До выздоровления","Вылечить весь отряд"};
        int middle=(r.w-14)/2;
        int count=restCount();
        for(int i=0;i<count;i++) {
            int x=r.x+(i%2)*(middle+14),y=r.y+88+i/2*42;
            Str title=labels[i];
            if(i<12) {
                int mins[]={10,30,60,120,180,240,300,360,480,720,1080,0};
                int span=i<8?mins[i]:(mins[i]+1439-t.minutes)%1440+1;
                title+="    "+t.after(span).time();
            }
            Rect box{x,y,middle,34};
            tubeKey(box,{Verb::Button,i},title,false,allowed?"Ждать. Esc прерывает ожидание":"Здесь нельзя отдыхать",allowed && !waiting);
        }
        c.text({r.x,r.bottom()-60,r.w,28},waiting?"Ожидание...   [Esc] Прервать":
            allowed?"Выберите продолжительность отдыха":"Здесь нельзя отдыхать",allowed?green:69,1);
    }
    void rest(int n) {
        if(!canWait() || n<0 || n>=restCount() || waiting)return;
        waiting=ui.lock=true;ui.events.clear();
        // Use the native alarm loop including interrupted rest, healing, events
        // and party effects. Escape remains available during the nested loop.
        game::PipAlarm(1024);
        if(ui.kind==Screen::Journal)game::PipAlarm(n+4);
        waiting=false;
        if(ui.kind==Screen::Journal){ui.dirty=true;ui.lock=false;quests.scan(true);}
    }
    void draw()override{
        housing();
        switch(tab){
        case 0:journal.draw(display);break;
        case 1:maps.draw(display);break;
        case 2:archive.draw(display);break;
        case 3:drawRest();break;
        }
        if(!ui.status.empty())canvas().text({display.x,display.bottom()+3,display.w,20},ui.status,green,1);
    }
    void scroll(Act a,int n)override {
        if(tab==0)journal.wheel(n);
        if(tab==1) {
            if(a.v==Verb::Inspect) maps.zoom=limit(maps.zoom-n,1,3);
            else maps.start+=n;
        }
        if(tab==2) {
            if (a.pane==1 || ui.mx>=display.x+display.w*41/100)archive.offset+=n;
            else archive.start+=n;
        }
    }
    void click(Act a,Event e,bool twice)override{
        if (a.v==Verb::Page) {clickSound();switchTo(a.n);return;}
        if(tab==0)journal.click(a,e);
        if(tab==1) {
            if(a.v==Verb::Select)maps.choose(a.n);
            if(a.v==Verb::Prev || a.v==Verb::Next)maps.start+=a.v==Verb::Next?maps.capacity:-maps.capacity;
            if(a.v==Verb::Display)fieldAfterClose(DIK_TAB);
            if(a.v==Verb::Plus || a.v==Verb::Minus)maps.zoom=limit(maps.zoom+(a.v==Verb::Plus?1:-1),1,3);
        }
        if(tab==2) {
            if (a.v==Verb::Select){archive.select(a.n);if(twice)archive.watch();}
            if (a.v==Verb::Confirm)archive.watch();
            if(a.v==Verb::Prev || a.v==Verb::Next){
                if(a.pane)archive.offset+=(a.v==Verb::Next?1:-1)*std::max(1,(display.h-80)/(fontHeight()+4));
                else archive.start+=(a.v==Verb::Next?1:-1)*archive.visible;
            }
        }
        if(tab==3 && a.v==Verb::Button)rest(a.n);
    }
    void toggleRest(){if(tab==3)closeScreen();else switchTo(3);}
    void key(Event e)override {
        if(tab==0 && journal.key(e))return;
        int k=e.code;
        if(k==DIK_ESCAPE)closeScreen();
        else if(keys.pressed(e,Wait))toggleRest();
        else if(k==DIK_TAB || k==DIK_RIGHT || k==DIK_LEFT)switchTo((tab+(k==DIK_LEFT || e.shift?3:1))%4);
        else if(k==DIK_UP || k==DIK_DOWN) {
            if(tab==1)maps.choose(maps.active+(k==DIK_DOWN?1:-1));
            if(tab==2)archive.select(archive.selected+(k==DIK_DOWN?1:-1));
        } else if(k==DIK_RETURN && tab==2)archive.watch();
        else if(k==DIK_NEXT || k==DIK_PRIOR) click({k==DIK_NEXT?Verb::Next:Verb::Prev,0,1},e,false);
    }
};
PipView pipView;
} // namespace refit
