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
struct CommandInfo {const char* ini;const char* label;int modern;int classic;int original;};
constexpr CommandInfo commands[]={
    {"None","",0,0,0},
    {"Inventory","Инвентарь",DIK_I,DIK_I,DIK_I},
    {"PipBoy","Pip-Boy",DIK_P,DIK_P,DIK_P},
    {"Map","Карта местности",DIK_TAB,DIK_TAB,DIK_TAB},
    {"Preview","Быстрый просмотр карты",DIK_M,0,0},
    {"Skills","Навыки",DIK_K,DIK_S,DIK_S},
    {"Character","Персонаж",DIK_C,DIK_C,DIK_C},
    {"Wait","Отдых",DIK_Z,DIK_Z,DIK_Z},
    {"Save","Сохранение",DIK_F4,DIK_F4,DIK_F4},
    {"Load","Загрузка",DIK_F5,DIK_F5,DIK_F5},
    {"QuickSave","Быстрое сохранение",DIK_F6,DIK_F6,DIK_F6},
    {"QuickLoad","Быстрая загрузка",DIK_F7,DIK_F7,DIK_F7},
    {"Center","К управляемому персонажу",DIK_HOME,DIK_HOME,DIK_HOME},
    {"Up","Камера вверх",DIK_W,DIK_UP,0},
    {"Left","Камера влево",DIK_A,DIK_LEFT,0},
    {"Down","Камера вниз",DIK_S,DIK_DOWN,0},
    {"Right","Камера вправо",DIK_D,DIK_RIGHT,0},
    {"Hand","Сменить руку",DIK_B,DIK_B,DIK_B},
    {"Mode","Следующий режим атаки",DIK_X,DIK_N,DIK_N},
    {"Reload","Перезарядка",DIK_R,0,0},
    {"Combat","Начать бой",DIK_F,DIK_A,DIK_A},
    {"EndTurn","Завершить ход",DIK_SPACE,DIK_SPACE,DIK_SPACE},
    {"EndCombat","Завершить бой",DIK_RETURN,DIK_RETURN,DIK_RETURN},
    {"Reach","Показать зону движения",DIK_V,DIK_V,0},
    {"Outline","Подсветка объектов",DIK_LSHIFT,DIK_LSHIFT,0},
    {"Labels","Подписи предметов",DIK_LMENU,DIK_LMENU,0},
    {"Log","Журнал событий",DIK_J,0,0},
    {"Orders","Приказы отряду",DIK_G,0,0},
    {"Hud","Скрыть панели",DIK_H,0,0},
    {"Slot1","Быстрый слот 1",DIK_1,Ctrl+DIK_1,0},
    {"Slot2","Быстрый слот 2",DIK_2,Ctrl+DIK_2,0},
    {"Slot3","Быстрый слот 3",DIK_3,Ctrl+DIK_3,0},
    {"Slot4","Быстрый слот 4",DIK_4,Ctrl+DIK_4,0},
    {"Slot5","Быстрый слот 5",DIK_5,Ctrl+DIK_5,0},
    {"Slot6","Быстрый слот 6",DIK_6,Ctrl+DIK_6,0},
    {"Slot7","Быстрый слот 7",DIK_7,Ctrl+DIK_7,0},
    {"Slot8","Быстрый слот 8",DIK_8,Ctrl+DIK_8,0},
    {"Slot9","Быстрый слот 9",DIK_9,Ctrl+DIK_9,0},
    {"Slot10","Быстрый слот 0",DIK_0,Ctrl+DIK_0,0},
    {"Skill1","Скрытность",Ctrl+DIK_1,DIK_1,DIK_1},
    {"Skill2","Взлом",Ctrl+DIK_2,DIK_2,DIK_2},
    {"Skill3","Кража",Ctrl+DIK_3,DIK_3,DIK_3},
    {"Skill4","Ловушки",Ctrl+DIK_4,DIK_4,DIK_4},
    {"Skill5","Первая помощь",Ctrl+DIK_5,DIK_5,DIK_5},
    {"Skill6","Доктор",Ctrl+DIK_6,DIK_6,DIK_6},
    {"Skill7","Наука",Ctrl+DIK_7,DIK_7,DIK_7},
    {"Skill8","Ремонт",Ctrl+DIK_8,DIK_8,DIK_8},
    {"ToggleBelt","Быстрые слоты",DIK_Q,0,0},
    {"Pointer","Сменить режим курсора",DIK_Y,DIK_M,DIK_M},
    {"Options","Меню игры",DIK_O,DIK_O,DIK_O},
    {"Help","Справка",DIK_F1,DIK_F1,DIK_F1},
    {"Time","Показать дату и время",DIK_SLASH,DIK_SLASH,DIK_SLASH},
    {"Pause","Пауза",Ctrl+DIK_P,Ctrl+DIK_P,Ctrl+DIK_P},
    {"TurnLeft","Повернуться влево",DIK_COMMA,DIK_COMMA,DIK_COMMA},
    {"TurnRight","Повернуться вправо",DIK_PERIOD,DIK_PERIOD,DIK_PERIOD},
    {"Dim","Уменьшить яркость",DIK_MINUS,DIK_MINUS,DIK_MINUS},
    {"Bright","Увеличить яркость",DIK_EQUALS,DIK_EQUALS,DIK_EQUALS},
    {"Quieter","Уменьшить громкость",DIK_F2,DIK_F2,DIK_F2},
    {"Louder","Увеличить громкость",DIK_F3,DIK_F3,DIK_F3},
    {"Regroup","Собраться",Ctrl+DIK_R,DIK_R,0},
    {"Spread","Рассредоточиться",Ctrl+DIK_X,DIK_X,0},
    {"Holster","Убрать оружие",Ctrl+DIK_H,DIK_H,0},
    {"HealTeam","Вылечиться",Ctrl+DIK_F,DIK_F,0}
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
        case DIK_SPACE:return "Пробел";case DIK_TAB:return "Tab";case DIK_HOME:return "Home";
        case DIK_RETURN:return "Enter";case DIK_ESCAPE:return "Esc";case DIK_BACK:return "Backspace";
        case DIK_UP:return "Вверх";case DIK_DOWN:return "Вниз";case DIK_LEFT:return "Влево";case DIK_RIGHT:return "Вправо";
        case DIK_LMENU:return "Левый Alt";case DIK_RMENU:return "Правый Alt";
        case DIK_LSHIFT:return "Левый Shift";case DIK_RSHIFT:return "Правый Shift";
        case DIK_LCONTROL:return "Левый Ctrl";case DIK_RCONTROL:return "Правый Ctrl";
        case DIK_F11:return "F11";case DIK_F12:return "F12";case DIK_GRAVE:return "~";
        case DIK_NEXT:return "PgDn";case DIK_PRIOR:return "PgUp";
        case DIK_COMMA:return ",";case DIK_PERIOD:return ".";case DIK_SLASH:return "/";
        case DIK_MINUS:return "-";case DIK_EQUALS:return "=";
    }
    char name[64]{};
    if(GetKeyNameTextA(((k&127)<<16)|((k&128)<<17),name,sizeof name))return name;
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
        if(key=="Пробел")key="ПР";
        else if(key=="Влево")key="<";
        else if(key=="Вправо")key=">";
        else if(key=="Вверх")key="^";
        else if(key=="Вниз")key="v";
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
