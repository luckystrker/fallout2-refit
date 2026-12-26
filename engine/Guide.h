// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace refit {
// Fallout's original help is a static picture drawn in a separate palette.
// Build the replacement from the same profile the game uses for input.
struct GuideView final:View {
    enum Topic { Explore, Viewport, Objects, Skirmish, Friends, BeltKeys, Expertise, System, TextAndLog, TopicCount };
    struct Entry{
        Str action,key;
        int cmd=0;
        int skill=-1,icon=0;
        Str content;
    };
    std::vector<Entry> entries;
    bool open=false,finished=false;
    int topic=0,offset=0,rows=0;
    static const char* name(int tab){
        const char* names[]={tr("Основное","Basics"),tr("Камера","Camera"),tr("Предметы","Items"),tr("Бой","Combat"),tr("Отряд","Party"),tr("Быстрые слоты","Quick slots"),tr("Навыки","Skills"),tr("Игра","Game"),tr("Поиск и журнал","Search and log")};
        return names[limit(tab,0,TopicCount-1)];
    }
    Rect layout()const override{return {0,0,screenW()>=960?940:790,screenH()>=586?570:472};}
    void section(int tab){
        topic=limit(tab,0,TopicCount-1);offset=0;entries.clear();
        auto action=[this](int cmd){entries.push_back({commands[cmd].label(),keys.name(cmd),cmd});};
        auto list=[&](std::initializer_list<int> ids){for(int k:ids)action(k);};
        auto note=[this](const Str& text,const Str& key){entries.push_back({text,key});};
        switch(topic){
        case Explore:
            list({Bag,Character,Pip,AreaMap,Glance,Wait,Skills,ClockInfo,Expand,ToggleBelt,HideHud,CyclePointer,OptionsMenu,ControlsHelp});
            break;
        case Viewport:
            list({North,West,South,East,Center,TurnLeft,TurnRight});
            note(tr("Изменить масштаб","Zoom"),tr("Колесо","Wheel"));
            note(tr("Двигать камеру","Pan"),tr("Удерживать СКМ","Hold middle button"));
            note(tr("Переключить руку","Switch hands"),tr("Нажать СКМ","Middle-click"));
            note(tr("Развернуть карту","Expand map"),tr("Пробел на карте","Space on map"));
            break;
        case Objects:
            list({Outline,Labels});
            note(tr("Действия с объектом","Object actions"),
                directObjectMenu()?tr("ПКМ","Right-click"):tr("Alt + ПКМ","Alt + right-click"));
            note(tr("Поиск в текущем списке","Search current list"),"Ctrl+F");
            note(tr("Сменить раскладку","Change keyboard layout"),tr("Tab при поиске","Tab in search"));
            note(tr("Сменить категорию","Switch category"),"1 - 7");
            note(tr("Перенести один предмет","Transfer one item"),tr("Двойной щелчок","Double-click"));
            note(tr("Переместить стопку","Move stack"),tr("Shift + ЛКМ","Shift + click"));
            note(tr("Указать количество","Choose quantity"),tr("Ctrl + ЛКМ","Ctrl + click"));
            note(tr("Выбрать получателя","Choose recipient"),tr("Кнопка Кому","To button"));
            note(tr("Назначить слот","Assign slot"),tr("Перетащить вверх","Drag up"));
            note(tr("Отменить выбор","Cancel selection"),"Esc");
            break;
        case Skirmish:
            list({Fight,ChangeHand,ChangeMode,Reload,Range,EndTurn,EndFight});
            note(tr("Список атак","Attack list"),tr("Кнопка режима","Mode button"));
            note(tr("Следующий режим","Next mode"),tr("ПКМ по оружию","Right-click weapon"));
            note(tr("Выбрать патроны","Select ammo"),tr("Счётчик патронов","Ammo counter"));
            note(tr("Выбрать цель лечения","Choose healing target"),tr("ПКМ по лекарству","Right-click meds"));
            break;
        case Friends:
            list({Orders,Gather,Spread,Holster,HealTeam});
            note(tr("Посмотреть рюкзак","View pack"),tr("ЛКМ по портрету","Click portrait"));
            note(tr("Приказы спутнику","Companion orders"),tr("ПКМ по портрету","Right-click portrait"));
            note(tr("Помочь лекарством","Use meds on ally"),tr("На портрет","On portrait"));
            note(tr("Найти участника боя","Find combatant"),tr("ЛКМ в очереди","Click turn order"));
            break;
        case BeltKeys:
            action(ToggleBelt);
            note(tr("Автоматический режим","Auto mode"),tr("Только назначенные","Assigned only"));
            for(int i=0;i<10;++i){
                action(Slot1+i);
                auto item=shortcut(player(),i);
                auto& row=entries.back();
                row.skill=item.skill;
                row.icon=item.pid?item.fid:0;
                row.content=item.title;
                if(item.pid)row.content+=item.count?"   x"+num(item.count):tr("   Нет в запасе","   Out of stock");
            }
            note(tr("Освободить слот","Clear slot"),tr("Ctrl + ПКМ","Ctrl + right-click"));
            note(tr("Поменять местами","Swap"),tr("Перетащить","Drag"));
            note(tr("Оружие во вторую руку","Equip in other hand"),tr("ПКМ по слоту","Right-click slot"));
            break;
        case Expertise:
            action(Skills);
            for(int i=0;i<8;++i)entries.push_back({skillTitle(i),keys.name(Skill1+i),Skill1+i});
            note(tr("Положить на панель","Add to panel"),tr("Перетащить навык","Drag a skill"));
            break;
        case System:
            list({Save,Load,QuickSave,QuickLoad,GamePause,DimScreen,Brighten,VolumeDown,VolumeUp});
            note(tr("Язык в главном меню","Language at main menu"),"Ctrl+L");
            note(tr("Применить настройки","Apply settings"),"Ctrl+Enter");
            note(tr("Исходный интерфейс","Original interface"),"F8");
            note(tr("Вернуться из окна","Close window"),"Esc");
            break;
        case TextAndLog:
            note(tr("Поиск в текущем списке","Search current list"),"Ctrl+F");
            note(tr("Раскладка при вводе","Keyboard while typing"),"Tab");
            note(tr("Выделить всё","Select all"),"Ctrl+A");
            note(tr("Выделить часть текста","Select text"),tr("Shift + стрелки","Shift + arrows"));
            note(tr("Перейти на слово","Move by word"),tr("Ctrl + стрелки","Ctrl + arrows"));
            note(tr("Очистить поле","Clear text"),"Ctrl+Backspace");
            note(tr("Выйти из поля поиска","Leave search box"),"Esc");
            note(tr("Разделы Пип-Боя","Pip-Boy sections"),tr("Влево / Вправо","Left / Right"));
            note(tr("Фильтр заданий","Quest filter"),"1 - 7");
            note(tr("Перейти к заданию","Select quest"),tr("Вверх / Вниз","Up / Down"));
            note(tr("В начало или конец","First or last quest"),"Home / End");
            note(tr("Перелистнуть задания","Page through quests"),"PgUp / PgDn");
            note(tr("Листать описание","Scroll description"),"Shift + PgUp / PgDn");
            note(tr("Отметить прочитанным","Mark as read"),"Enter");
            note(tr("Добавить в избранное","Toggle favorite"),tr("F / ПКМ","F / right-click"));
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
        {Font f(103);c.text({34,29,172,30},tr("СПРАВКА","HELP"),brass,1,true);}
        for(int i=0;i<TopicCount;++i){
            int y=top+(bt-top)*i/TopicCount;
            int bottom=top+(bt-top)*(i+1)/TopicCount;
            ui.keycap({28,y,184,bottom-y-2},{Verb::Group,i},name(i),"",topic==i);
        }
        c.text({35,c.h-112,169,30},settings.format(Scheme),soft,1);
        ui.push({30,c.h-69,180,36},{Verb::Close},tr("Закрыть","Close"),tr("Назад   [Esc]","Back   [Esc]"));
        int x=259,w=c.w-x-39;
        c.text({x,43,w-180,27},upper(name(topic)),green);
        c.text({x+w-177,43,177,27},tr("КЛАВИША","KEY"),soft,2);
        c.line(x,75,x+w,75,olive,true);
        int available=c.h-166;
        int step=topic==Expertise?37:std::max(29,fontHeight()+9);
        int total=int(entries.size());
        // Reclaim the pager row when the last one or two commands can fit.
        int minimum=std::max(topic==Expertise?35:topic==BeltKeys?25:22,fontHeight()+6);
        bool fits=total>0 && total*minimum<=available+23;
        if(fits)step=std::min(step,(available+23)/total);
        rows=std::max(1,(available+(fits?23:0))/step);
        offset=limit(offset,0,int(entries.size())-rows);
        int keyW=w*37/100;
        for(int i=0;i<rows && i+offset<int(entries.size());++i){
            auto& row=entries[i+offset];
            Rect box{x,81+i*step,w,step};
            Act a{Verb::Select,i+offset};
            if(i%2)c.fill(box,99);
            if(ui.over==a)currentRow(box,false,true);
            bool skill=row.cmd>=Skill1 && row.cmd<=Skill8;
            bool slot=row.cmd>=Slot1 && row.cmd<=Slot10;
            int margin=skill?46:10;
            if(skill)stampSkill(c,{x+6,box.cy()-16,32,32},row.cmd-Skill1);
            int keysSpace=slot?std::max(w/6,std::min(keyW,widthOf(row.key)+16)):keyW;
            int room=w-keysSpace-margin-6;
            bool overflow=widthOf(row.key)>keysSpace-5;
            Str hint=row.action;
            if(slot){
                int start=std::min(149,room*44/100);
                int size=std::min(32,box.h-2);
                Rect icon{x+margin+start,box.cy()-size/2,size,size};
                int inset=start+size+7;
                Str value=row.content.empty()?tr("Пусто","Empty"):row.content;
                if(row.skill>=0)stampSkill(c,icon,row.skill);
                else if(row.icon>0)c.fit(row.icon,icon);
                c.text({x+margin+inset,box.y,room-inset,step},value,row.content.empty()?olive:green);
                overflow=overflow || widthOf(value)>room-inset;
                hint+="   "+value;
                room=start-4;
            }
            c.text({x+margin,box.y,room,step},row.action,ui.over==a?cream:soft);
            c.text({x+w-keysSpace,box.y,keysSpace-5,step},row.key,green,2);
            if(widthOf(row.action)>room || overflow)hint+="    "+row.key;
            else hint.clear();
            ui.add(box,a,hint);
        }
        if(int(entries.size())>rows)rail({x+w+6,81,3,rows*step},offset,rows,int(entries.size()));
        c.line(x,c.h-(fits?59:84),x+w,c.h-(fits?59:84),olive,true);
        pageDirections({x,c.h-77,w,25},offset,rows,int(entries.size()));
        c.text({x,c.h-52,w,23},tr("Переназначение в настройках управления","Rebind in control settings"),olive,1);
    }
    void close()override{finished=true;}
    void scroll(Act,int delta)override{offset+=delta;}
    void seek(int,int pos)override{offset=pos;}
    void key(Event e)override{
        int k=e.code;
        if(k==DIK_ESCAPE || keys.pressed(e,ControlsHelp)){closeScreen();return;}
        if(k==DIK_TAB || k==DIK_RIGHT || k==DIK_LEFT)section((topic+TopicCount+(k==DIK_LEFT || e.shift?-1:1))%TopicCount);
        if(k==DIK_UP || k==DIK_DOWN)offset+=k==DIK_UP?-1:1;
        if(k==DIK_PRIOR || k==DIK_NEXT)offset+=k==DIK_PRIOR?-rows:rows;
        if(k==DIK_HOME || k==DIK_END)offset=k==DIK_HOME?0:int(entries.size());
        if(k>=DIK_1 && k<=DIK_1+TopicCount-1)section(k-DIK_1);
    }
    void click(Act a,Event,bool)override{
        if(a.v==Verb::Group)section(a.n);
        if(a.v==Verb::Next || a.v==Verb::Prev)offset+=a.v==Verb::Next?rows:-rows;
    }
};
GuideView guide;
} // namespace refit
