// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace refit {
// Low byte is a DirectInput scan code. The high bits describe a chord,
// independent of the active keyboard layout or the window being edited.
enum Chord { Ctrl=256, Shift=512, Alt=1024 };
enum Command {
    NoCommand, Bag, Pip, AreaMap, Glance, Skills, Character, Wait, Save, Load, QuickSave, QuickLoad,
    Center, North, West, South, East, ChangeHand, ChangeMode, Reload, Fight, EndTurn, EndFight, Range,
    Outline, Labels, Expand, Orders, HideHud,
    Slot1, Slot2, Slot3, Slot4, Slot5, Slot6, Slot7, Slot8, Slot9, Slot10,
    Skill1, Skill2, Skill3, Skill4, Skill5, Skill6, Skill7, Skill8,
    ToggleBelt, CyclePointer, OptionsMenu, ControlsHelp, ClockInfo, GamePause, TurnLeft, TurnRight,
    DimScreen, Brighten, VolumeDown, VolumeUp, Gather, Spread, Holster, HealTeam,
    CommandCount
};
struct CommandInfo {const char* ini;Phrase label;int modern;int classic;int original;};
constexpr CommandInfo commands[]={
    {"None","",0,0,0},
    {"Inventory",Phrase{"Инвентарь","Inventory"},DIK_I,DIK_I,DIK_I},
    {"PipBoy","Pip-Boy",DIK_P,DIK_P,DIK_P},
    {"Map",Phrase{"Карта местности","Local map"},DIK_TAB,DIK_TAB,DIK_TAB},
    {"Preview",Phrase{"Быстрый просмотр карты","Quick map"},DIK_M,0,0},
    {"Skills",Phrase{"Навыки","Skills"},DIK_K,DIK_S,DIK_S},
    {"Character",Phrase{"Персонаж","Character"},DIK_C,DIK_C,DIK_C},
    {"Wait",Phrase{"Отдых","Rest"},DIK_Z,DIK_Z,DIK_Z},
    {"Save",Phrase{"Сохранение","Save Game"},DIK_F4,DIK_F4,DIK_F4},
    {"Load",Phrase{"Загрузка","Load Game"},DIK_F5,DIK_F5,DIK_F5},
    {"QuickSave",Phrase{"Быстрое сохранение","Quicksave"},DIK_F6,DIK_F6,DIK_F6},
    {"QuickLoad",Phrase{"Быстрая загрузка","Quickload"},DIK_F7,DIK_F7,DIK_F7},
    {"Center",Phrase{"К управляемому персонажу","Center on active character"},DIK_HOME,DIK_HOME,DIK_HOME},
    {"Up",Phrase{"Камера вверх","Pan up"},DIK_W,DIK_UP,0},
    {"Left",Phrase{"Камера влево","Pan left"},DIK_A,DIK_LEFT,0},
    {"Down",Phrase{"Камера вниз","Pan down"},DIK_S,DIK_DOWN,0},
    {"Right",Phrase{"Камера вправо","Pan right"},DIK_D,DIK_RIGHT,0},
    {"Hand",Phrase{"Сменить руку","Switch hands"},DIK_B,DIK_B,DIK_B},
    {"Mode",Phrase{"Следующий режим атаки","Next attack mode"},DIK_X,DIK_N,DIK_N},
    {"Reload",Phrase{"Перезарядка","Reload"},DIK_R,0,0},
    {"Combat",Phrase{"Начать бой","Start combat"},DIK_F,DIK_A,DIK_A},
    {"EndTurn",Phrase{"Завершить ход","End turn"},DIK_SPACE,DIK_SPACE,DIK_SPACE},
    {"EndCombat",Phrase{"Завершить бой","End combat"},DIK_RETURN,DIK_RETURN,DIK_RETURN},
    {"Reach",Phrase{"Показать зону движения","Show movement range"},DIK_V,DIK_V,0},
    {"Outline",Phrase{"Подсветка объектов","Highlight objects"},DIK_LSHIFT,DIK_LSHIFT,0},
    {"Labels",Phrase{"Подписи предметов","Item labels"},DIK_LMENU,DIK_LMENU,0},
    {"Log",Phrase{"Журнал событий","Message log"},DIK_J,0,0},
    {"Orders",Phrase{"Приказы отряду","Party orders"},DIK_G,0,0},
    {"Hud",Phrase{"Скрыть панели","Hide interface"},DIK_H,0,0},
    {"Slot1",Phrase{"Быстрый слот 1","Quick slot 1"},DIK_1,Ctrl+DIK_1,0},
    {"Slot2",Phrase{"Быстрый слот 2","Quick slot 2"},DIK_2,Ctrl+DIK_2,0},
    {"Slot3",Phrase{"Быстрый слот 3","Quick slot 3"},DIK_3,Ctrl+DIK_3,0},
    {"Slot4",Phrase{"Быстрый слот 4","Quick slot 4"},DIK_4,Ctrl+DIK_4,0},
    {"Slot5",Phrase{"Быстрый слот 5","Quick slot 5"},DIK_5,Ctrl+DIK_5,0},
    {"Slot6",Phrase{"Быстрый слот 6","Quick slot 6"},DIK_6,Ctrl+DIK_6,0},
    {"Slot7",Phrase{"Быстрый слот 7","Quick slot 7"},DIK_7,Ctrl+DIK_7,0},
    {"Slot8",Phrase{"Быстрый слот 8","Quick slot 8"},DIK_8,Ctrl+DIK_8,0},
    {"Slot9",Phrase{"Быстрый слот 9","Quick slot 9"},DIK_9,Ctrl+DIK_9,0},
    {"Slot10",Phrase{"Быстрый слот 0","Quick slot 0"},DIK_0,Ctrl+DIK_0,0},
    {"Skill1",Phrase{"Скрытность","Sneak"},Ctrl+DIK_1,DIK_1,DIK_1},
    {"Skill2",Phrase{"Взлом","Lockpick"},Ctrl+DIK_2,DIK_2,DIK_2},
    {"Skill3",Phrase{"Кража","Steal"},Ctrl+DIK_3,DIK_3,DIK_3},
    {"Skill4",Phrase{"Ловушки","Traps"},Ctrl+DIK_4,DIK_4,DIK_4},
    {"Skill5",Phrase{"Первая помощь","First Aid"},Ctrl+DIK_5,DIK_5,DIK_5},
    {"Skill6",Phrase{"Доктор","Doctor"},Ctrl+DIK_6,DIK_6,DIK_6},
    {"Skill7",Phrase{"Наука","Science"},Ctrl+DIK_7,DIK_7,DIK_7},
    {"Skill8",Phrase{"Ремонт","Repair"},Ctrl+DIK_8,DIK_8,DIK_8},
    {"ToggleBelt",Phrase{"Быстрые слоты","Quick slots"},DIK_Q,0,0},
    {"Pointer",Phrase{"Сменить режим курсора","Cycle cursor mode"},DIK_Y,DIK_M,DIK_M},
    {"Options",Phrase{"Меню игры","Game menu"},DIK_O,DIK_O,DIK_O},
    {"Help",Phrase{"Справка","Help"},DIK_F1,DIK_F1,DIK_F1},
    {"Time",Phrase{"Показать дату и время","Show date and time"},DIK_SLASH,DIK_SLASH,DIK_SLASH},
    {"Pause",Phrase{"Пауза","Pause"},Ctrl+DIK_P,Ctrl+DIK_P,Ctrl+DIK_P},
    {"TurnLeft",Phrase{"Повернуться влево","Turn left"},DIK_COMMA,DIK_COMMA,DIK_COMMA},
    {"TurnRight",Phrase{"Повернуться вправо","Turn right"},DIK_PERIOD,DIK_PERIOD,DIK_PERIOD},
    {"Dim",Phrase{"Уменьшить яркость","Dim screen"},DIK_MINUS,DIK_MINUS,DIK_MINUS},
    {"Bright",Phrase{"Увеличить яркость","Brighten screen"},DIK_EQUALS,DIK_EQUALS,DIK_EQUALS},
    {"Quieter",Phrase{"Уменьшить громкость","Volume down"},DIK_F2,DIK_F2,DIK_F2},
    {"Louder",Phrase{"Увеличить громкость","Volume up"},DIK_F3,DIK_F3,DIK_F3},
    {"Regroup",Phrase{"Собраться","Regroup"},Ctrl+DIK_R,DIK_R,0},
    {"Spread",Phrase{"Рассредоточиться","Spread out"},Ctrl+DIK_X,DIK_X,0},
    {"Holster",Phrase{"Убрать оружие","Holster weapons"},Ctrl+DIK_H,DIK_H,0},
    {"HealTeam",Phrase{"Вылечиться","Heal up"},Ctrl+DIK_F,DIK_F,0}
};
static_assert(sizeof(commands)/sizeof(commands[0])==CommandCount,"Command list");
bool modifier(int k){return k==DIK_LSHIFT || k==DIK_RSHIFT || k==DIK_LCONTROL || k==DIK_RCONTROL || k==DIK_LMENU || k==DIK_RMENU;}
int chord(int k,bool ctrlKey,bool shiftKey,bool altKey){
    return k+(ctrlKey && k!=DIK_LCONTROL && k!=DIK_RCONTROL?Ctrl:0)+
        (shiftKey && k!=DIK_LSHIFT && k!=DIK_RSHIFT?Shift:0)+(altKey && k!=DIK_LMENU && k!=DIK_RMENU?Alt:0);
}
Str scanName(int k){
    if(!k)return "-";
    if(k>=DIK_1 && k<=DIK_0)return Str(1,"1234567890"[k-2]);
    if(k>=DIK_Q && k<=DIK_P)return Str(1,"QWERTYUIOP"[k-DIK_Q]);
    if(k>=DIK_A && k<=DIK_L)return Str(1,"ASDFGHJKL"[k-DIK_A]);
    if(k>=DIK_Z && k<=DIK_M)return Str(1,"ZXCVBNM"[k-DIK_Z]);
    if(k>=DIK_F1 && k<=DIK_F10)return "F"+num(k-DIK_F1+1);
    switch(k){
        case DIK_SPACE:return tr("Пробел","Space");case DIK_TAB:return "Tab";case DIK_HOME:return "Home";
        case DIK_RETURN:return "Enter";case DIK_ESCAPE:return "Esc";case DIK_BACK:return "Backspace";
        case DIK_UP:return tr("Вверх","Up");case DIK_DOWN:return tr("Вниз","Down");case DIK_LEFT:return tr("Влево","Left");case DIK_RIGHT:return tr("Вправо","Right");
        case DIK_LMENU:return tr("Левый Alt","Left Alt");case DIK_RMENU:return tr("Правый Alt","Right Alt");
        case DIK_LSHIFT:return tr("Левый Shift","Left Shift");case DIK_RSHIFT:return tr("Правый Shift","Right Shift");
        case DIK_LCONTROL:return tr("Левый Ctrl","Left Ctrl");case DIK_RCONTROL:return tr("Правый Ctrl","Right Ctrl");
        case DIK_F11:return "F11";case DIK_F12:return "F12";case DIK_GRAVE:return "~";
        case DIK_NEXT:return "PgDn";case DIK_PRIOR:return "PgUp";
        case DIK_END:return "End";case DIK_INSERT:return "Ins";case DIK_DELETE:return "Del";
        case DIK_CAPITAL:return "Caps Lock";case DIK_SCROLL:return "Scroll Lock";
        case DIK_NUMLOCK:return "Num Lock";case DIK_NUMPADENTER:return "Num Enter";
        case DIK_ADD:return "Num +";case DIK_SUBTRACT:return "Num -";
        case DIK_MULTIPLY:return "Num *";case DIK_DIVIDE:return "Num /";case DIK_DECIMAL:return "Num .";
        case DIK_LBRACKET:return "[";case DIK_RBRACKET:return "]";
        case DIK_APOSTROPHE:return "'";case DIK_BACKSLASH:return "\\";case DIK_SEMICOLON:return ";";
        case 0xC5:return "Pause"; // DIK_PAUSE is absent in the legacy DirectInput header.
        case DIK_SYSRQ:return "PrtSc";
        case DIK_COMMA:return ",";case DIK_PERIOD:return ".";case DIK_SLASH:return "/";
        case DIK_MINUS:return "-";case DIK_EQUALS:return "=";
    }
    if(keypadDigit(k)!=k)return "Num "+scanName(keypadDigit(k));
    char name[64]{};
    if(GetKeyNameTextA(((k&127)<<16)|((k&128)<<17),name,sizeof name) && !(uiEnglish && usesCyrillic(name)))return name;
    return "#"+num(k);
}
Str chordName(int code){
    return Str(code&Ctrl?"Ctrl+":"")+(code&Shift?"Shift+":"")+(code&Alt?"Alt+":"")+scanName(code&255);
}
// Import the physical keys configured in Party Orders. If our preset already
// uses a key, use an available chord and show it in both editors.
int configuredOrders[4]={DIK_R,DIK_X,DIK_H,DIK_F};
void readOrders(){
    const char* names[]={"RegroupOrderKey","SpreadOrderKey","HolsterOrderKey","HealingOrderKey"};
    for(int i=0;i<4;++i){
        auto k=int(GetPrivateProfileIntA("SETTINGS",names[i],commands[Gather+i].classic,".\\party_op.ini"));
        configuredOrders[i]=(k>0 && k<256 && !modifier(k) && k!=DIK_F8 && k!=DIK_ESCAPE)?k:0;
    }
}
int presetOrder(int i,int profile){
    int assigned[4]={};
    for(int j=0;j<=i-Gather;++j){
        int raw=configuredOrders[j];
        if(!raw)continue;
        for(int mod:{0,int(Ctrl),int(Shift),int(Alt),Ctrl+Shift}){
            int value=raw|mod;bool used=value==(Alt+DIK_F4);
            for(int k=1;k<Gather;++k)if((profile?commands[k].classic:commands[k].modern)==value){used=true;break;}
            for(int k=0;k<j;++k)if(assigned[k]==value)used=true;
            if(!used){assigned[j]=value;break;}
        }
    }
    return assigned[i-Gather];
}
struct Bindings {
    int profile=0;
    std::array<int,CommandCount> custom{};
    void reset(int which){
        profile=which;
        if(which<2)for(int i=1;i<CommandCount;++i)custom[i]=get(i);
    }
    int get(int i)const{
        if(i<=0 || i>=CommandCount)return 0;
        if(profile!=2 && i>=Gather)return presetOrder(i,profile);
        return profile==2?custom[i]:profile?commands[i].classic:commands[i].modern;
    }
    Command find(int code,int ignore=0)const{
        if(code)for(int i=1;i<CommandCount;++i)if(i!=ignore && get(i)==code)return Command(i);
        return NoCommand;
    }
    bool held(int action)const{
        int b=get(action),k=b&255;
        return k && heldKeys[k] && (modifier(k) || b==chord(k,ctrl(),shift(),alt()));
    }
    bool pressed(Event e,int action)const{return get(action)==chord(e.code,e.ctrl,e.shift,e.alt);}
    Str name(int i)const{return chordName(get(i));}
    Str badge(int i,int width)const{
        auto full=name(i);
        if(widthOf(full)<=width)return full;
        int code=get(i);
        Str key=scanName(code&255);
        if(key==tr("Пробел","Space"))key=tr("ПР","SP");
        else if(key==tr("Влево","Left"))key="<";
        else if(key==tr("Вправо","Right"))key=">";
        else if(key==tr("Вверх","Up"))key="^";
        else if(key==tr("Вниз","Down"))key="v";
        Str prefix=Str(code&Ctrl?"C":"")+(code&Shift?"S":"")+(code&Alt?"A":"");
        if(prefix.empty())return ellipsis(key,width);
        return ellipsis(prefix+"+"+key,width);
    }
    Str closeHint(int i)const{return get(i)?"   ["+name(i)+" / Esc]":"   [Esc]";}
    Str hint(int i)const{return get(i)?"   ["+name(i)+"]":"";}
    static bool valid(int i,int code){
        if(i<=0 || i>=CommandCount || code<0 || code>=2048)return false;
        if(!code)return true;
        int scan=code&255;
        if(!scan || scan==DIK_LWIN || scan==DIK_RWIN || scan==DIK_ESCAPE || scan==DIK_F8 ||
           scan==DIK_BACK || (code&Alt && (scan==DIK_F4 || scan==DIK_TAB)))return false;
        // Standalone modifiers may serve as held controls. Assigning a tap
        // to Ctrl itself would also fire it inside every Ctrl combination.
        if(modifier(scan))return code==scan && (i==Outline || i==Labels || i==Range || i==Glance);
        return true;
    }
    int assign(int i,int key){
        if(!valid(i,key))return -1;
        if(auto conflict=find(key,i))return conflict;
        if(profile!=2)reset(profile);
        profile=2;custom[i]=key;return 0;
    }
    void read(const Str& path){
        readOrders();reset(0);
        for(int i=1;i<CommandCount;++i) {
            int code=GetPrivateProfileIntA("Keys",commands[i].ini,custom[i],path.c_str());
            if(valid(i,code))custom[i]=code;
        }
        profile=limit(GetPrivateProfileIntA("Controls","Profile",0,path.c_str()),0,2);
    }

};
Bindings keys;
} // namespace refit
