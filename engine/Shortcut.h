// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace refit {
struct SkillView final:View {
    int selected=0,chosen=0;
    int source()const override{return int(world::getInt(FO_VAR_skldxwin));}
    bool available()const override{return source()>0 && lookup(source());}
    Rect layout()const override{return {0,0,764,492};}
    void init()override{
        selected=chosen=0;
        auto& c=ui.background;c.body({0,0,c.w,c.h});
        c.metal({22,23,354,344});c.metal({379,23,362,344});
        c.plate({40,35,318,30});
        c.panel(86,{265,0,308,230},{393,36,331,274},9,9,false);
        c.slit({35,372,691,26});
    }
    void draw()override{
        auto& c=canvas();
        c.text({41,36,316,28},"НАВЫКИ    /    "+upper(nameOf(player())),cream,1,true);
        for(int i=0;i<8;++i){
            int y=72+i*35;
            Act a{Verb::Select,i};
            Rect r{37,y,323,34};
            bool hot=ui.over==a;
            c.panel(ui.pressed==a?120:119,{0,0,86,32},{r.x,y,238,33},8,7);
            c.decal(selected==i?83:85,r.x+10,y+14);
            c.text({r.x+22,y,139,32},skillTitle(i),hot || selected==i?cream:brass,0,true);
            c.text({r.x+159,y,71,32},keys.badge(Skill1+i,71),hot?cream:sand,2,true);
            c.slit({279,y+3,77,27});
            c.text({280,y+3,75,27},num(game::skill_level(player(),skillIds[i]))+"%",selected==i?green:soft,1);
            ui.add(r,a,"Выбрать навык или перетащить в быстрый слот");
        }
        int n=ui.over.v==Verb::Select?ui.over.n:selected;
        c.fit(skillArt(n),{407,49,303,117});
        {Font f(103);c.text({405,171,305,26},upper(skillTitle(n)),ink,1);}
        c.line(417,198,698,198,ink);
        c.paragraph({417,206,284,89},label(game::skill_description(skillIds[n])),ink);
        ui.keycap({394,315,153,35},{Verb::Close},"Назад","Выйти без выбора");
        ui.keycap({551,315,171,35},{Verb::Confirm},"Применить","Применить выбранный навык   [Enter]");
        c.text({41,372,677,26},ui.status.empty()?"Перетащите навык в слот. ПКМ снимает назначение.":ui.status,green,1);
        for(int i=0;i<10;++i){
            Rect r{35+70*i,403,65,61};auto h=shortcut(player(),i);
            Act a{Verb::Shortcut,i};
            drawSlot(c,r,h,i,ui.over==a,ui.pressed==a);
            ui.add(r,a,(h.title.empty()?"Назначить выбранный навык":h.title)+keys.hint(Slot1+i));
        }
        if(ui.dragging && ui.pressed.v==Verb::Select)c.fit(skillArt(ui.pressed.n),{ui.mx-25,ui.my-24,50,48});
    }
    void use(int n){
        if(n>=0 && n<8){chosen=n+1;closeScreen();}
    }
    void put(int slot,int skill){
        assign(player(),slot,-1-skill);
        ui.message(skillTitle(skill)+"    /    "+keys.name(Slot1+slot));
    }
    void key(Event e)override{
        int k=e.code;
        if(k==DIK_ESCAPE){closeScreen();return;}
        if(k==DIK_UP || k==DIK_DOWN)selected=(selected+(k==DIK_UP?7:1))%8;
        if(k==DIK_RETURN)use(selected);
        auto a=keys.find(chord(k,e.ctrl,e.shift,e.alt));
        if(a>=Skill1 && a<=Skill8)use(a-Skill1);
        else if(a>=Slot1 && a<=Slot10)put(a-Slot1,selected);
    }
    void click(Act a,Event e,bool twice)override{
        if(a.v==Verb::Select){
            selected=a.n;
            if(twice)use(selected);
        }
        if(a.v==Verb::Confirm)use(selected);
        if(a.v==Verb::Shortcut){
            if(e.code)assign(player(),a.n,0);
            else put(a.n,selected);
        }
    }
    void scroll(Act,int by)override{selected=limit(selected+by,0,7);}
    void drag(Act a,Act b,Event)override{
        if(b.v!=Verb::Shortcut)return;
        if(a.v==Verb::Select)put(b.n,a.n);
        if(a.v==Verb::Shortcut)swapAssignment(player(),a.n,b.n);
    }
};
SkillView skillView;
long __stdcall skillResult(long original){
    int n=skillView.chosen;skillView.chosen=0;
    return enabled && original>=0 && n>=1 && n<=8?n:original;
}
} // namespace refit
