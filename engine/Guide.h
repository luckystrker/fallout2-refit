// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace refit {
// Fallout's original help is a static picture drawn in a separate palette.
// Build the replacement from the same profile the game uses for input.
struct GuideView final:View {
    enum Topic { Explore, Viewport, Objects, Skirmish, Friends, BeltKeys, Expertise, System, TopicCount };
    struct Entry{Str action,key;int cmd=0;};
    std::vector<Entry> entries;
    bool open=false,finished=false;
    int topic=0,offset=0,rows=0;
    static const char* name(int tab){
        static const char* names[]={"Основное","Камера","Предметы","Бой","Отряд","Быстрые слоты","Навыки","Игра"};
        return names[limit(tab,0,TopicCount-1)];
    }
    Rect layout()const override{return {0,0,screenW()>=960?940:790,screenH()>=586?570:472};}
    void section(int tab){
        topic=limit(tab,0,TopicCount-1);offset=0;entries.clear();
        auto action=[this](int cmd){entries.push_back({commands[cmd].label,keys.name(cmd),cmd});};
        auto list=[&](std::initializer_list<int> ids){for(int k:ids)action(k);};
        auto note=[this](const Str& text,const Str& key){entries.push_back({text,key});};
        switch(topic){
        case Explore:
            list({Bag,Character,Pip,AreaMap,Glance,Wait,Skills,ClockInfo,Expand,ToggleBelt,HideHud,CyclePointer,OptionsMenu,ControlsHelp});
            break;
        case Viewport:
            list({North,West,South,East,Center,TurnLeft,TurnRight});
            note("Изменить масштаб","Колесо");
            note("Двигать камеру","Удерживать СКМ");
            note("Переключить руку","Нажать СКМ");
            note("Развернуть карту","Пробел на карте");
            break;
        case Objects:
            list({Outline,Labels});
            note("Действия с объектом","ПКМ");
            note("Поиск в текущем списке","Ctrl+F");
            note("Между РУ и EN","Tab при поиске");
            note("Сменить категорию","1 - 7");
            note("Перенести один предмет","Двойной щелчок");
            note("Переместить стопку","Shift + ЛКМ");
            note("Указать количество","Ctrl + ЛКМ");
            note("Выбрать получателя","Кнопка Кому");
            note("Назначить слот","Перетащить вверх");
            note("Отменить выбор","Esc");
            break;
        case Skirmish:
            list({Fight,ChangeHand,ChangeMode,Reload,Range,EndTurn,EndFight});
            note("Список атак","Кнопка режима");
            note("Следующий режим","ПКМ по оружию");
            note("Выбрать патроны","Счётчик патронов");
            note("Выбрать цель лечения","ПКМ по лекарству");
            break;
        case Friends:
            list({Orders,Gather,Spread,Holster,HealTeam});
            note("Посмотреть рюкзак","ЛКМ по портрету");
            note("Приказы спутнику","ПКМ по портрету");
            note("Помочь лекарством","На портрет");
            note("Найти участника боя","ЛКМ в очереди");
            break;
        case BeltKeys:
            action(ToggleBelt);
            for(int i=0;i<10;++i)action(Slot1+i);
            note("Освободить слот","Ctrl + ПКМ");
            note("Поменять местами","Перетащить");
            note("Оружие во вторую руку","ПКМ по слоту");
            break;
        case Expertise:
            action(Skills);
            for(int i=0;i<8;++i)entries.push_back({skillTitle(i),keys.name(Skill1+i),Skill1+i});
            note("Положить на панель","Перетащить навык");
            break;
        case System:
            list({Save,Load,QuickSave,QuickLoad,GamePause,DimScreen,Brighten,VolumeDown,VolumeUp});
            note("Исходный интерфейс","F8");
            note("Вернуться из окна","Esc");
            break;
        }
    }
    void init()override{
        finished=false;section(Explore);
        auto& c=ui.background;
        c.body({0,0,c.w,c.h});c.metal({17,18,206,c.h-36});
        c.plate({28,28,184,35});
        terminalFrame(c,{224,0,c.w-224,c.h});
        c.slit({29,c.h-113,182,32});
    }
    void draw()override{
        auto& c=canvas();
        int top=72,bt=c.h-121;
        {Font f(103);c.text({34,29,172,30},"СПРАВКА",brass,1,true);}
        for(int i=0;i<TopicCount;++i){
            int y=top+(bt-top)*i/TopicCount;
            int bottom=top+(bt-top)*(i+1)/TopicCount;
            ui.keycap({28,y,184,bottom-y-2},{Verb::Group,i},name(i),"",topic==i);
        }
        c.text({35,c.h-112,169,30},settings.format(Scheme),soft,1);
        ui.push({30,c.h-69,180,36},{Verb::Close},"Закрыть","Назад   [Esc]");
        int x=259,w=c.w-x-39;
        c.text({x,43,w-180,27},upper(name(topic)),green);
        c.text({x+w-177,43,177,27},"КЛАВИША",soft,2);
        c.line(x,75,x+w,75,olive,true);
        int step=topic==Expertise?37:std::max(29,fontHeight()+9);
        rows=std::max(1,(c.h-171)/step);
        offset=limit(offset,0,int(entries.size())-rows);
        int keyW=w*37/100;
        for(int i=0;i<rows && i+offset<int(entries.size());++i){
            auto& row=entries[i+offset];
            Rect box{x,81+i*step,w,step};
            Act a{Verb::Select,i+offset};
            if(i%2)c.fill(box,99);
            if(ui.over==a)currentRow(box,false,true);
            bool skill=row.cmd>=Skill1 && row.cmd<=Skill8;
            int margin=skill?46:10;
            if(skill)stampSkill(c,{x+6,box.y+2,32,32},row.cmd-Skill1);
            int room=w-keyW-margin-6;
            c.text({x+margin,box.y,room,step},row.action,ui.over==a?cream:soft);
            c.text({x+w-keyW,box.y,keyW-5,step},row.key,green,2);
            ui.add(box,a,row.action+"    "+row.key);
        }
        if(int(entries.size())>rows)rail({x+w+6,81,3,rows*step},offset,rows,int(entries.size()));
        c.line(x,c.h-84,x+w,c.h-84,olive,true);
        pageDirections({x,c.h-77,w,25},offset,rows,int(entries.size()));
        c.text({x,c.h-52,w,23},"Переназначение в настройках управления",olive,1);
    }
    void close()override{finished=true;}
    void scroll(Act,int delta)override{offset+=delta;}
    void key(Event e)override{
        int k=e.code;
        if(k==DIK_ESCAPE || keys.pressed(e,ControlsHelp)){closeScreen();return;}
        if(k==DIK_TAB || k==DIK_RIGHT || k==DIK_LEFT)section((topic+TopicCount+(k==DIK_LEFT || e.shift?-1:1))%TopicCount);
        if(k==DIK_UP || k==DIK_DOWN)offset+=k==DIK_UP?-1:1;
        if(k==DIK_PRIOR || k==DIK_NEXT)offset+=k==DIK_PRIOR?-rows:rows;
        if(k==DIK_HOME || k==DIK_END)offset=k==DIK_HOME?0:int(entries.size());
        if(k>=DIK_1 && k<=DIK_8)section(k-DIK_1);
    }
    void click(Act a,Event,bool)override{
        if(a.v==Verb::Group)section(a.n);
        if(a.v==Verb::Next || a.v==Verb::Prev)offset+=a.v==Verb::Next?rows:-rows;
    }
};
GuideView guide;
} // namespace refit
