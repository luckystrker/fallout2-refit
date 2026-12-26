// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace refit {
struct MenuView final:View {
    bool title=false;
    DWORD sent=0;
    int focus=0;
    static constexpr unsigned mainKeys[]={0,DIK_N,DIK_L,DIK_O,DIK_I,DIK_C,DIK_E};
    static constexpr unsigned pauseKeys[]={DIK_ESCAPE,DIK_S,DIK_L,DIK_P,DIK_E};
    const char* caption(int i)const {
        const char* main[]={tr("Продолжить","Continue"),tr("Новая игра","New Game"),tr("Загрузить","Load Game"),tr("Настройки","Preferences"),tr("Вступление","Intro"),tr("Авторы","Credits"),tr("Выход","Exit")};
        const char* pause[]={tr("Продолжить игру","Resume game"),tr("Сохранить","Save Game"),tr("Загрузить","Load Game"),tr("Настройки","Preferences"),tr("Выход","Exit")};
        return title?main[i]:pause[i];
    }
    explicit MenuView(bool title):title(title){}
    int count()const{return title?7:5;}
    bool ready(int i)const{return i>=0 && i<count() && (!title || i || catalogue.resume());}
    int source()const override{return int(title?world::main_window:world::optnwin);}
    bool available()const override{
        return source()>0 && lookup(source()) && (title?sprites.get(artBase+140).width==640:true);
    }
    bool restoreOnExit()const override{return !title;}
    Rect layout()const override{return title?Rect{0,0,640,480}:Rect{0,0,310,338};}
    Rect placement(Rect r)const override{
        if(!title)return View::placement(r);
        int w=std::min(screenW(),screenH()*4/3),h=w*3/4;
        return {(screenW()-w)/2,(screenH()-h)/2,w,h};
    }
    void init()override{
        sent=0;focus=0;
        auto& c=ui.background;
        if(title){
            catalogue.read();
            if(!catalogue.resume())focus=1;
            c.decal(140,0,0);
            c.part(140,{15,137,193,38},{15,260,193,38});
        }else {
            c.panel(220,{0,0,164,217},{0,0,c.w,c.h},15,15);
            c.plate({26,18,c.w-52,35});
            c.slit({28,c.h-45,c.w-56,25});
        }
    }
    void draw()override{
        auto& c=canvas();
        if(title) {
            Font f(104);
            TextSize normal(100);
            for(int i=0;i<count();++i){
                Rect row{16,14+i*41,191,36};Act a{Verb::Button,i};
                bool on=ready(i),hot=on && (ui.over==a || (ui.over.v!=Verb::Button && focus==i));
                if(!on)c.dim(row);
                c.decal(ui.pressed==a?300:299,30,19+i*41);
                Str label=upper(caption(i));
                TextSize fit(std::min(100,12900/std::max(1,widthOf(label))));
                c.text({61,row.y+1,132,34},label,hot?cream:on?brass:209,1,true);
                ui.add(row,a,"",on);
            }
            {
                Font labels(101);
                ui.keycap({16,433,58,29},{Verb::Language,Russian},"RU",
                    tr("Русский интерфейс","Russian interface")+Str("   [Ctrl+L]"),!uiEnglish);
                ui.keycap({75,433,58,29},{Verb::Language,English},"EN",
                    tr("Английский интерфейс","English interface")+Str("   [Ctrl+L]"),uiEnglish);
                if(!ui.status.empty())c.text({16,405,280,22},ui.status,amber);
            }
        }else{
            c.text({20,19,c.w-40,33},tr("ПАУЗА","PAUSED"),cream,1,true);
            for(int i=0;i<count();++i){
                Act a{Verb::Button,i};
                ui.keycap({28,62+45*i,c.w-56,42},a,caption(i),"",i==focus && ui.over.v==Verb::None);
            }
            Clock now;now.read();c.text({28,c.h-45,c.w-56,25},now.date()+"    "+now.time(),green,1);
        }
    }
    void switchTo(int choice){
        if(!title || sent || (choice!=Russian && choice!=English))return;
        if(settings[UiLanguage]==choice)return;
        ui.tip.clear();ui.status.clear();
        std::vector<IniEdit> entries{{prefsPath,"Options",optionDefs[UiLanguage].key,num(choice),{}}};
        bool saved=persist(entries);
        settings.value[UiLanguage]=choice;
        setLocale(choice);
        if(!saved)ui.message(tr("Язык изменён до выхода из игры","Language changed for this session only"));
        ui.dirty=true;
    }
    void choose(int i){
        if(!ready(i) || sent)return;
        focus=i;
        if(title)session.resumeSlot=i==0?catalogue.resume()->number:0;
        clickSound(true);
        sent=nowMs();ui.lock=true;ui.events.clear();
        static constexpr int home[]={'l','n','l','o','i','c','e'};
        static constexpr int paused[]={27,'s','l','p','e'};
        requestAction(title?home[i]:paused[i],title?(i?mainKeys[i]:DIK_L):pauseKeys[i]);
    }
    void close()override{choose(title?6:0);}
    void click(Act a,Event e,bool)override{
        if(e.code){if(!title)choose(0);return;}
        if(a.v==Verb::Language)switchTo(a.n);
        if(a.v==Verb::Button)choose(a.n);
    }
    void key(Event e)override{
        int k=e.code;
        if(title && e.ctrl && k==DIK_L){switchTo(uiEnglish?Russian:English);return;}
        if(k==DIK_UP || k==DIK_DOWN || k==DIK_TAB) {
            int n=k==DIK_UP || (k==DIK_TAB && e.shift)?-1:1;
            do{focus=(focus+count()+n)%count();}while(!ready(focus));
            ui.over={};return;
        }
        if(k==DIK_ESCAPE){choose(title?6:0);return;}
        if(k==DIK_RETURN || k==DIK_SPACE){choose(focus);return;}
        for(int i=0;i<count();++i)if(unsigned(k)==(title?mainKeys[i]:pauseKeys[i])){choose(i);return;}
        if(!title && (k==DIK_O || k==DIK_D))choose(0);
    }
    void resume(){
        if(sent && nowMs()-sent>200 && !otherModal()){
            ui.lock=false;sent=0;ui.dirty=true;
            if(title)session.resumeSlot=0;
        }
    }
    bool otherModal()const;
};
MenuView titleView(true),pauseView(false);
bool atMainMenu(){
    // Main menu event loop flag for the supported US 1.02d executable.
    // Do not bring up the menu while intro movies or credits are playing.
    constexpr DWORD inMainMenu=0x519504;
    return !sfall::IsGameLoaded() && !sfall::GetLoopFlags() && world::getInt(inMainMenu)==1 &&
           int(world::main_window)>0 && lookup(world::main_window)!=nullptr;
}
} // namespace refit
