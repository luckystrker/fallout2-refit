// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace refit {
struct SkillView final:View {
    int selected=0,chosen=0;
    bool byKeyboard=false;
    void hover(Act)override{byKeyboard=false;}
    int source()const override{return int(world::getInt(FO_VAR_skldxwin));}
    bool available()const override{return source()>0 && lookup(source());}
    Rect layout()const override{return {0,0,764,492};}
    void init()override{
        selected=chosen=0;byKeyboard=false;
        auto& c=ui.background;c.body({0,0,c.w,c.h});
        c.metal({22,23,354,344});c.metal({379,23,362,344});
        c.plate({40,35,318,30});
        c.panel(86,{265,0,308,230},{393,36,331,274},9,9,false);
        c.slit({35,372,691,26});
    }
    void draw()override{
        auto& c=canvas();
        c.text({41,36,316,28},tr("НАВЫКИ    /    ","SKILLS    /    ")+upper(nameOf(player())),cream,1,true);
        for(int i=0;i<8;++i){
            int y=72+i*35;
            Act a{Verb::Select,i};
            Rect r{37,y,323,34};
            bool hot=!byKeyboard && ui.over==a;
            // A skill has the same silhouette on the selector, on a world
            // target and on the quick rail. The full illustration stays on
            // the paper dossier, with enough room for the paper margins.
            c.panel(74,{0,0,94,67},{r.x,y,35,34},5,5);
            stampSkill(c,{r.x+1,y+1,32,32},i);
            c.panel(ui.pressed==a?120:119,{0,0,86,32},{r.x+36,y,202,33},8,7);
            if(selected==i || hot)c.rim({r.x,y,35,34},hot?cream:brass,hot?brass:amber);
            c.text({r.x+44,y,120,32},skillTitle(i),hot || selected==i?cream:brass,0,true);
            c.text({r.x+166,y,64,32},keys.badge(Skill1+i,64),hot?cream:sand,2,true);
            c.slit({279,y+3,77,27});
            if(selected==i)c.decal(83,284,y+14);
            c.text({290,y+3,61,27},num(game::skill_level(player(),skillIds[i]))+"%",selected==i?green:soft,2);
            ui.add(r,a,skillTitle(i)+keys.hint(Skill1+i)+tr("    Выбрать или перетащить в быстрый слот","    Select or drag to a quick slot"));
        }
        int n=ui.dragging && ui.pressed.v==Verb::Select?ui.pressed.n:
              !byKeyboard && ui.over.v==Verb::Select?ui.over.n:selected;
        c.fit(skillArt(n),{415,63,287,99});
        {Font f(103);c.text({405,171,305,26},upper(skillTitle(n)),ink,1);}
        c.line(417,198,698,198,ink);
        c.paragraph({417,206,284,89},abilityHelp(skillIds[n]),ink);
        ui.keycap({394,315,153,35},{Verb::Close},tr("Назад","Back"),tr("Выйти без выбора","Exit without choosing"));
        ui.keycap({551,315,171,35},{Verb::Confirm},tr("Применить","Use"),tr("Применить выбранный навык   [Enter]","Use selected skill   [Enter]"));
        c.text({41,372,677,26},ui.status.empty()?tr("Перетащите навык в слот. ПКМ снимает назначение.","Drag a skill to a slot. Right-click to clear it."):ui.status,green,1);
        for(int i=0;i<10;++i){
            Rect r{35+70*i,403,65,61};auto h=shortcut(player(),i);
            Act a{Verb::Shortcut,i};
            drawSlot(c,r,h,i,ui.over==a,ui.pressed==a);
            ui.add(r,a,(h.title.empty()?tr("Назначить выбранный навык","Assign selected skill"):h.title)+keys.hint(Slot1+i));
        }
        if(ui.dragging && ui.pressed.v==Verb::Select)stampSkill(c,{ui.mx-16,ui.my-16,32,32},ui.pressed.n);
    }
    void use(int n){
        if(n>=0 && n<8){chosen=n+1;closeScreen();}
    }
    void put(int slot,int skill){
        selected=skill;
        assign(player(),slot,-1-skill);
        ui.message(skillTitle(skill)+"    /    "+keys.name(Slot1+slot));
    }
    void key(Event e)override{
        int k=e.code;
        if(k==DIK_ESCAPE){closeScreen();return;}
        if(k==DIK_UP || k==DIK_DOWN){
            selected=(selected+(k==DIK_UP?7:1))%8;
            byKeyboard=true;
        }
        if(k==DIK_RETURN)use(selected);
        auto a=keys.find(chord(k,e.ctrl,e.shift,e.alt));
        if(a>=Skill1 && a<=Skill8)use(a-Skill1);
        else if(a>=Slot1 && a<=Slot10)put(a-Slot1,selected);
    }
    void click(Act a,Event e,bool twice)override{
        if(a.v==Verb::Select){
            selected=a.n;byKeyboard=false;
            if(twice)use(selected);
        }
        if(a.v==Verb::Confirm)use(selected);
        if(a.v==Verb::Shortcut){
            if(e.code)assign(player(),a.n,0);
            else put(a.n,selected);
        }
    }
    void scroll(Act,int by)override{byKeyboard=true;selected=limit(selected+by,0,7);}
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
