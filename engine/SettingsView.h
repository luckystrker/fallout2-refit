// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace refit {
struct SettingsView final:View {
    Preferences before,draft;
    int group=Play,first=0,line=0,capture=0,waitingMod=0;
    bool accepted=false;
    std::vector<int> rows;
    static constexpr int visible=9,rowH=46;
    int source()const override{return world::getInt(FO_VAR_prfwin);}
    bool available()const override{return source()>0 && lookup(source());}
    bool editing()const override{return capture!=0;}
    bool modal()const override{return capture!=0;}
    Rect layout()const override{return {0,0,screenW()<1080?796:998,600};}
    void collect(int page){
        group=limit(page,0,Sections-1);
        rows.clear();first=line=0;capture=waitingMod=0;ui.status.clear();
        for(int i=0;i<OptionCount;++i)if(optionDefs[i].section==page)rows.push_back(i);
        if(group==Controls)for(int i=1;i<CommandCount;++i)rows.push_back(OptionCount+i);
    }
    void init()override{
        before.read(true);
        // A language selected on the title screen may be session-only.
        before.value[UiLanguage]=settings[UiLanguage];
        draft=before;
        accepted=false;collect(Play);
        auto& c=ui.background;
        c.body({0,0,c.w,c.h});
        c.panel(220,{0,0,164,217},{20,21,222,481},16,16);
        c.panel(220,{0,0,164,217},{246,22,c.w-269,483},12,12);
        c.slit({247,22,c.w-273,33});
        c.plate({35,36,193,39});
        // Preserve the complete stamped badge without repeating its centre.
        c.part(246,{0,0,207,8},{24,507,215,8});
        c.part(246,{0,12,207,64},{24,515,215,57});
        c.part(246,{0,84,207,5},{24,572,215,5});
        c.slit({249,477,c.w-278,25});
        c.slit({249,509,c.w-278,27});
    }
    void moveFocus(int delta){
        line=limit(line+delta,0,int(rows.size())-1);
        first=limit(first,line-visible+1,line);
        first=limit(first,0,int(rows.size())-visible);
    }
    void nudge(int id,int by){
        if(id>=OptionCount){capture=id-OptionCount;waitingMod=0;return;}
        const auto& d=optionDefs[id];
        int next=draft[id]+by*d.step;
        if(d.high==1 || *d.values() || id==Resolution)next=next<d.low?d.high:next>d.high?d.low:next;
        draft.value[id]=limit(next,d.low,d.high);
        if(id==Scheme)draft.bindings.profile=draft[id];
        if(id==UiLanguage)previewLanguage();
    }
    void bind(int code){
        if(!capture)return;
        int conflict=draft.bindings.assign(capture,code);
        if(conflict) {
            ui.message(conflict<0?tr("Системная клавиша","Reserved key"):tr("Уже назначено   ","Already assigned   ")+Str(commands[conflict].label()));
            waitingMod=0;return;
        }
        draft.value[Scheme]=draft.bindings.profile;
        capture=waitingMod=0;ui.status.clear();
    }
    void slide(int id,int x){
        if(id<0 || id>=OptionCount)return;
        auto& d=optionDefs[id];
        auto bar=range();
        double f=limit(x-bar.x-10,0,bar.w-21)/double(bar.w-21);
        draft.value[id]=limit(d.low+int(std::lround(f*(d.high-d.low)/d.step))*d.step,d.low,d.high);
    }
    void previewLanguage(){
        setLocale(draft[UiLanguage]);
        ui.status.clear();ui.tip.clear();ui.dirty=true;
    }
    void leave()override{setLocale(settings[UiLanguage]);}
    void resetSection(){
        for(auto i:rows)if(i<OptionCount)draft.value[i]=optionDefs[i].initial;
        if(group==Controls)draft.bindings.reset(0);
        if(group==Display)previewLanguage();
        ui.message(tr("Значения раздела восстановлены","Section defaults restored"));
    }
    void apply(){
        if(!draft.write(before)){ui.message(tr("Не удалось записать настройки","Could not save settings"));return;}
        accepted=true;settings=draft;settings.apply();closeScreen();
    }
    void close()override{setLocale(settings[UiLanguage]);requestAction(accepted?13:27,accepted?DIK_RETURN:DIK_ESCAPE);}
    void key(Event e)override{
        int k=e.code;
        if(capture){
            if(k==DIK_ESCAPE){capture=waitingMod=0;ui.status.clear();return;}
            if(modifier(k)){waitingMod=k;return;}
            bind(k==DIK_BACK?0:chord(k,e.ctrl,e.shift,e.alt));return;
        }
        if(k==DIK_TAB){collect((group+Sections+(e.shift?-1:1))%Sections);return;}
        if(k==DIK_ESCAPE){closeScreen();return;}
        if(k==DIK_RETURN && e.ctrl){apply();return;}
        if(k==DIK_UP || k==DIK_DOWN)moveFocus(k==DIK_UP?-1:1);
        if(k==DIK_PRIOR || k==DIK_NEXT)moveFocus(k==DIK_PRIOR?-visible:visible);
        if(k==DIK_HOME || k==DIK_END)moveFocus(k==DIK_HOME?-100:100);
        if(k==DIK_LEFT || k==DIK_RIGHT || k==DIK_RETURN || k==DIK_SPACE)nudge(rows[line],k==DIK_LEFT?-1:1);
    }
    void tick(DWORD)override{
        if(capture && waitingMod && !heldKeys[waitingMod]){bind(waitingMod);ui.dirty=true;}
        if(ui.dragging && ui.pressed.v==Verb::Quantity){slide(ui.pressed.n,ui.mx);ui.dirty=true;}
    }
    void click(Act a,Event e,bool)override{
        if(capture){capture=waitingMod=0;ui.status.clear();return;}
        if(a.v==Verb::Group)collect(a.n);
        if(a.v==Verb::Select || a.v==Verb::Minus || a.v==Verb::Plus){
            line=a.pane;nudge(a.n,(a.v==Verb::Minus || e.code)?-1:1);
        }
        if(a.v==Verb::Quantity){line=a.pane;slide(a.n,e.x);}
        if(a.v==Verb::Prev || a.v==Verb::Next)moveFocus(a.v==Verb::Prev?-visible:visible);
        if(a.v==Verb::Confirm)apply();
        if(a.v==Verb::Cancel)closeScreen();
        if(a.v==Verb::Clear)resetSection();
    }
    void drag(Act start,Act,Event e)override{if(start.v==Verb::Quantity)slide(start.n,e.x);}
    void scroll(Act a,int step)override{
        if(capture)return;
        if(a.v==Verb::Quantity)nudge(a.n,-step);
        else if(a.v==Verb::Group)collect(limit(group+step,0,Sections-1));
        else {
            first=limit(first+step,0,int(rows.size())-visible);
            line=limit(line,first,std::min(first+visible,int(rows.size()))-1);
        }
    }
    Rect range()const{return {canvas().w-286,0,canvas().w>900?156:137,20};}
    Str detail(int id)const {
        if(id>=OptionCount)return tr("Нажмите для назначения. Backspace снимает привязку.","Click to assign. Backspace clears the binding.");
        auto& d=optionDefs[id];
        if(d.store==HrpFile || d.store==SfallParty)return tr("Изменение вступит в силу после перезапуска игры.","Takes effect after restarting the game.");
        if(*d.advice())return d.advice();
        return "";
    }
    void drawRow(int n,int y);
    void draw()override;
};
SettingsView settingsView;
void SettingsView::drawRow(int n,int y){
    int i=rows[n],x=249,w=canvas().w-x-26,right=x+w;
    Rect row{x,y,w,44};
    auto& c=canvas();
    bool hot=row.inside(ui.mx,ui.my);
    bool binding=i>OptionCount;
    bool changed=binding?draft.bindings.get(i-OptionCount)!=before.bindings.get(i-OptionCount):draft[i]!=before[i];
    static const int plates[]={41,119,198,280,358};
    c.panel(240,{7,plates[n%5],188,76},row,14,14);
    if(changed || hot || line==n)c.decal(changed?84:83,x+14,y+20);
    Str label=binding?commands[i-OptionCount].label():optionDefs[i].title();
    int col=right-(w>590?295:251);
    if(widthOf(label)>col-x-34)stockName({x+29,y+4,col-x-34,35},label,hot || line==n?cream:brass);
    else c.text({x+29,y+5,col-x-34,33},label,hot || line==n?cream:brass,0,true);
    Str hint=detail(i);
    Act a{Verb::Select,i,n};
    ui.add(row,a,hint);
    if(binding){
        bool listening=capture==i-OptionCount;
        ui.keycap({col+5,y+5,right-col-15,34},a,listening?tr("Нажмите клавишу","Press a key"):draft.bindings.name(i-OptionCount),hint,listening);
        return;
    }
    auto& d=optionDefs[i];int v=draft[i];
    auto value=draft.format(i);
    if(d.high==1){
        c.part(243,{0,v*25,22,25},{col+13,y+10,22,25},true);
        c.slit({col+46,y+10,right-col-66,24});
        c.text({col+48,y+10,right-col-70,24},value,v?green:olive,1);
        return;
    }
    if(*d.values() || i==Resolution){
        c.part(242,{0,(v%4)*47,46,47},{col-1,y+2,39,40},true);
        ui.keycap({col+42,y+6,30,32},{Verb::Minus,i,n},"<",hint);
        c.slit({col+73,y+9,right-col-117,26});
        c.text({col+75,y+9,right-col-121,26},value,green,1);
        ui.keycap({right-43,y+6,30,32},{Verb::Plus,i,n},">",hint);
    }else{
        Rect slider=range();slider.y=y+12;
        c.part(240,{384,44,240,20},slider);
        c.decal(ui.pressed==Act{Verb::Quantity,i,n}?247:241,
                slider.x+(slider.w-21)*(v-d.low)/(d.high-d.low),y+16);
        ui.add({slider.x,y+5,slider.w,34},{Verb::Quantity,i,n},hint);
        int at=slider.right()+4;
        c.slit({at,y+9,right-at-11,26});c.text({at+2,y+9,right-at-15,26},value,green,1);
    }
}
void SettingsView::draw(){
    auto& c=canvas();
    {Font title(103);c.text({35,36,193,39},tr("НАСТРОЙКИ","PREFERENCES"),cream,1,true);}
    for(int i=0;i<Sections;++i)
        ui.keycap({31,84+50*i,201,44},{Verb::Group,i},groupNames[i],"",group==i);
    c.text({250,23,c.w-280,31},upper(groupNames[group]),green,1);
    for(int i=0;i<visible && first+i<int(rows.size());++i)drawRow(first+i,58+i*rowH);
    if(rows.size()<visible){
        int top=58+int(rows.size())*rowH;
        Rect cover{249,top,c.w-275,471-top};
        c.panel(220,{0,0,164,217},cover,15,15);
        // One recessed grille under the last control. Leave the rest of the
        // plate clear rather than repeating a second Vault badge.
        if(cover.h>=44){
            static const int louvers[]={249,259,270};
            for(int i=-2;i<=2;++i)for(int j=0;j<3;++j)
                c.part(114,{432,louvers[j],38,7},{cover.cx()+i*46-19,cover.cy()-14+j*11,38,7},true);
        }
    }
    pageDirections({257,477,c.w-296,25},first,visible,int(rows.size()));
    bool restart=draft[Resolution]!=before[Resolution] || draft[Windowed]!=before[Windowed] || draft[DirectControl]!=before[DirectControl];
    auto info=ui.status;
    if(info.empty())info=capture?tr("Сочетание клавиш    /    Esc отменяет ввод","Key combination    /    Esc to cancel"):restart?tr("Потребуется перезапуск игры","Restart required"):tr("Tab  Раздел     Стрелки  Изменить     Ctrl + Enter  Применить","Tab  Section     Arrows  Change     Ctrl + Enter  Apply");
    c.text({253,509,c.w-285,27},info,restart || !ui.status.empty()?amber:soft,1);
    int step=(c.w-276)/3;
    ui.keycap({249,540,step-3,37},{Verb::Clear},tr("Сброс раздела","Reset section"),tr("Восстановить значения только в этом разделе","Restore defaults in this section only"));
    ui.keycap({249+step,540,step-3,37},{Verb::Cancel},tr("Отмена","Cancel"),tr("Закрыть без изменений","Discard changes and close"));
    ui.keycap({249+step*2,540,step,37},{Verb::Confirm},tr("Применить","Apply"),tr("Сохранить все изменения   [Ctrl + Enter]","Save all changes   [Ctrl + Enter]"));
}
} // namespace refit
