// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace refit {
// All values stay in the dialog's working copy until Apply. Native preferences
// pass through PrefEnd_ for the original volume, palette and AI updates.
enum Section { Play, Graphics, Sounds, Display, Controls, Combat, Party, Saves, Sections };
const char* groupNames[]={"Игровой процесс","Графика и разрешение","Звук","Интерфейс","Управление","Бой","Спутники","Сохранения"};
enum Option {
    Difficulty, Running, Violence, Language, GameSpeed, FastDoors, AutoKeys,
    Resolution, Windowed, Brightness, WorldScale, MouseScale,
    Master, Music, Effects, Voice, Subtitles,
    WindowScale, FontScale, SpeechScale, BeltMode, ReadSpeed, Hints, ItemGlow, OutlineMode, GroundColor, CorpseColor, ContainerColor, DoorColor, LiftColor, DeviceColor,
    Scheme, ScrollRate, EdgeScroll, Follow, MouseSpeed,
    FightDifficulty, FightSpeed, PlayerSpeed, EnemyGlow, CombatLog, CombatLooks, Taunts, DamageNumbers, SmartCamera, Forecast, Initiative, AutoEnd,
    DirectControl, Portraits, ClearPath, KeepClose, AutoReload,
    ArrivalSave, CombatSave, ExitSave, TimerSave, Period, QuickMax, AutoMax, OptionCount
};
enum Store { RefitSetting, EngineInt, EngineReal, EngineVolume, SfallInitial, HrpFile, KeyboardScheme, SfallParty };
struct OptionDef {
    Section section;
    const char* key;
    const char* title;
    int low,high,step,initial;
    Store store=RefitSetting;
    DWORD address=0;
    const char* values="";
    const char* advice="";
};
constexpr char colors[]="Нет|Зеленый|Янтарный|Белый|Красный|Синий|Бирюзовый";
constexpr char scales[]="Авто|100%|125%|150%|175%|200%";
constexpr char fonts[]="Авто|100%|110%|125%|150%";
constexpr int sizes[]={100,100,125,150,175,200};
constexpr int fontSizes[]={100,100,110,125,150};
constexpr int resolutions[][2]={{0,0},{800,600},{1024,768},{1280,720},{1280,800},{1366,768},{1440,800},{1600,900},{1920,1080},{1920,1200},{2560,1440},{3440,1440},{3840,2160}};
constexpr OptionDef optionDefs[]={
    {Play,"game_difficulty","Сложность игры",0,2,1,1,EngineInt,0x6639BC,"Легко|Нормально|Сложно"},
    {Play,"running","Всегда бежать",0,1,1,1,EngineInt,0x663998},
    {Play,"violence_level","Жестокость",0,3,1,3,EngineInt,0x6639B8,"Нет|Минимум|Обычно|Максимум"},
    {Play,"language_filter","Фильтр брани",0,1,1,0,EngineInt,0x663978},
    {Play,"SpeedMultiInitial","Скорость игры",25,1000,25,100,SfallInitial,0,"","Скорость sfall при запуске. Цифровой блок по-прежнему меняет ее в игре."},
    {Play,"Doors","Открывать двери по пути",0,1,1,1,RefitSetting,0,"","Только обычные незапертые двери вне боя."},
    {Play,"Keys","Использовать подходящий ключ",0,1,1,1},
    {Graphics,"Resolution","Разрешение",0,12,1,0,HrpFile},
    {Graphics,"WINDOWED","Оконный режим",0,1,1,1,HrpFile},
    {Graphics,"brightness","Яркость",100,118,1,100,EngineReal,0x6638D0},
    {Graphics,"WorldScale","Приближение мира",0,5,1,0,RefitSetting,0,scales,"Колесо мыши меняет приближение в игре. Размер панелей сохраняется."},
    {Graphics,"MouseScale","Размер курсора",0,5,1,0,RefitSetting,0,scales},
    {Sounds,"master_volume","Общая громкость",0,100,5,68,EngineVolume,0x663980},
    {Sounds,"music_volume","Музыка",0,100,5,68,EngineVolume,0x663990},
    {Sounds,"sndfx_volume","Эффекты",0,100,5,68,EngineVolume,0x663970},
    {Sounds,"speech_volume","Речь",0,100,5,68,EngineVolume,0x66397C},
    {Sounds,"subtitles","Субтитры",0,1,1,1,EngineInt,0x663974},
    {Display,"UiScale","Окна и панели",0,5,1,0,RefitSetting,0,scales,"Размер ограничен доступным местом. Авто подбирает масштаб по экрану."},
    {Display,"FontScale","Основной текст",0,4,1,0,RefitSetting,0,fonts},
    {Display,"SpeechScale","Текст диалогов",0,4,1,0,RefitSetting,0,fonts},
    {Display,"Belt","Быстрые слоты справа",0,2,1,0,RefitSetting,0,"Авто|Открыты|Свёрнуты","В автоматическом режиме панель открыта, когда у персонажа есть назначения. Клавиши работают и в свёрнутом виде."},
    {Display,"text_base_delay","Время показа текста",100,600,50,350,EngineReal,0x6638E0},
    {Display,"Hints","Задержка подсказок",100,1200,50,400},
    {Display,"item_highlight","Выделение предметов",0,1,1,1,EngineInt,0x6639A4},
    {Display,"OutlineMode","Подсветка объектов",0,2,1,2,RefitSetting,0,"Удержание|Переключение|Оба режима","Короткое нажатие переключает подсветку. Удержание временно включает ее."},
    {Display,"Ground","Предметы на земле",0,6,1,1,RefitSetting,0,colors},
    {Display,"Corpse","Тела с добычей",0,6,1,2,RefitSetting,0,colors},
    {Display,"Container","Контейнеры",0,6,1,3,RefitSetting,0,colors},
    {Display,"Door","Двери и переходы",0,6,1,6,RefitSetting,0,colors},
    {Display,"Lift","Лестницы и лифты",0,6,1,6,RefitSetting,0,colors},
    {Display,"Device","Терминалы и устройства",0,6,1,5,RefitSetting,0,colors},
    {Controls,"Profile","Раскладка",0,2,1,0,KeyboardScheme,0,"Современная|Классическая|Своя","Выберите действие ниже и нажмите сочетание. Backspace снимает назначение."},
    {Controls,"PanSpeed","Скорость камеры",1,10,1,5},
    {Controls,"EdgeScroll","Прокрутка у края экрана",0,1,1,1},
    {Controls,"Follow","Следовать за героем",0,1,1,0},
    {Controls,"mouse_sensitivity","Чувствительность мыши",100,250,10,100,EngineReal,0x6638E8},
    {Combat,"combat_difficulty","Сложность боя",0,2,1,1,EngineInt,0x6639B4,"Легко|Нормально|Сложно"},
    {Combat,"combat_speed","Скорость анимаций",0,50,1,0,EngineInt,0x66399C},
    {Combat,"player_speedup","Ускорять и свои действия",0,1,1,0,EngineInt,0x663984},
    {Combat,"target_highlight","Подсветка целей",0,2,1,1,EngineInt,0x6639B0,"Нет|При наведении|Всегда"},
    {Combat,"combat_messages","Боевые сообщения",0,1,1,1,EngineInt,0x6639AC,"Кратко|Подробно"},
    {Combat,"combat_looks","Описание противника",0,1,1,1,EngineInt,0x6639C0},
    {Combat,"combat_taunts","Реплики в бою",0,1,1,1,EngineInt,0x663988},
    {Combat,"Damage","Числа урона",0,1,1,1},
    {Combat,"SmartCamera","Следить за важными действиями",0,1,1,1},
    {Combat,"Forecast","Путь и затраты ОД",0,1,1,1},
    {Combat,"Initiative","Очередь ходов",0,1,1,1},
    {Combat,"EndTurn","Автоматически завершать ход",0,1,1,1,RefitSetting,0,"","Когда нет очков действий, бонусного движения и доступных бесплатных действий."},
    {Party,"Mode","Управление в бою",0,2,1,2,SfallParty,0,"Автономно|Указать цель|Полное"},
    {Party,"Portraits","Портреты и состояние",0,1,1,1},
    {Party,"ClearPath","Освобождать проход",0,1,1,1},
    {Party,"KeepClose","Следовать за героем",0,1,1,1},
    {Party,"AutoReload","Перезаряжать отряд после боя",0,1,1,1,RefitSetting,0,"","При неоднозначном выборе патронов запись появится в журнале."},
    {Saves,"Arrival","При входе в локацию",0,1,1,1},
    {Saves,"Fight","После боя",0,1,1,1},
    {Saves,"Departure","Перед выходом на карту мира",0,1,1,1},
    {Saves,"Timer","По таймеру",0,1,1,1},
    {Saves,"Minutes","Интервал",1,120,1,15},
    {Saves,"Quick","Быстрых на прохождение",1,15,1,5},
    {Saves,"Auto","Автоматических на прохождение",1,30,1,10}
};
static_assert(sizeof(optionDefs)/sizeof(optionDefs[0])==OptionCount,"All options have a descriptor");
Str partName(const char* values,int index){
    auto* p=values;
    for(int i=0;i<index;++i){auto* e=std::strchr(p,'|');if(!e)return {};p=e+1;}
    auto* q=std::strchr(p,'|');
    return q?Str(p,size_t(q-p)):Str(p);
}
const Str prefsPath=".\\RefitPrefs.ini",hrpPath=".\\f2_res.ini",enginePath=".\\ddraw.ini",partyPath=".\\mods\\sfall-mods.ini";
double readReal(DWORD address){
    long halves[2]={world::getInt(address),world::getInt(address+4)};
    double result=0;
    std::memcpy(&result,halves,8);
    return result;
}
void writeReal(DWORD address,double d){
    long halves[2];std::memcpy(halves,&d,8);
    world::setInt(address)=halves[0];world::setInt(address+4)=halves[1];
}
struct Preferences {
    std::array<int,OptionCount> value{};
    Bindings bindings;
    int initialW=0,initialH=0;
    int operator[](int i)const{return value[i];}
    void defaults(){
        for(int i=0;i<OptionCount;++i)value[i]=optionDefs[i].initial;
        bindings.reset(0);
    }
    void read(bool gameValues=false){
        defaults();bindings.read(prefsPath);
        initialW=GetPrivateProfileIntA("MAIN","SCR_WIDTH",screenW(),hrpPath.c_str());
        initialH=GetPrivateProfileIntA("MAIN","SCR_HEIGHT",screenH(),hrpPath.c_str());
        for(int i=0;i<OptionCount;++i){
            auto& d=optionDefs[i];int n=d.initial;
            switch(d.store) {
                case EngineInt:if(gameValues)n=world::getInt(d.address);break;
                case EngineVolume:if(gameValues)n=int(std::lround(world::getInt(d.address)*100./32767));break;
                case EngineReal:if(gameValues)n=int(std::lround(readReal(d.address)*100));break;
                case SfallInitial:n=GetPrivateProfileIntA("Speed",d.key,n,enginePath.c_str());break;
                case HrpFile:
                    if(i==Resolution){
                        for(int j=1;j<=d.high;++j)if(resolutions[j][0]==initialW && resolutions[j][1]==initialH)n=j;
                    }else n=GetPrivateProfileIntA("MAIN",d.key,n,hrpPath.c_str());
                    break;
                case SfallParty:{
                    int mode=GetPrivateProfileIntA("CombatControl","Mode",2,partyPath.c_str());
                    n=mode==3?1:mode==2?2:0;
                    break;
                }
                case KeyboardScheme:n=bindings.profile;break;
                default:n=GetPrivateProfileIntA("Options",d.key,n,prefsPath.c_str());
            }
            value[i]=limit(n,d.low,d.high);
        }
    }
    Str format(int i)const{
        auto& d=optionDefs[i];int n=value[i];
        if(*d.values)return partName(d.values,n-d.low);
        if(i==Resolution)return num(n?resolutions[n][0]:initialW)+" x "+num(n?resolutions[n][1]:initialH);
        if(d.high==1)return n?"Вкл.":"Выкл.";
        if(i==Period)return num(n)+" мин.";
        if(i==ReadSpeed)return num(n/100)+","+num(n%100/10)+" с";
        if(i==Hints)return num(n)+" мс";
        if(i==GameSpeed || i==MouseSpeed || i==Brightness || d.store==EngineVolume)return num(n)+"%";
        return num(n);
    }
    void apply()const{
        textPercent=fontSizes[value[FontScale]];
        uiScale=value[WindowScale]?sizes[value[WindowScale]]*10:0;
        tooltipDelay=value[Hints];
        keys=bindings;
        savePolicy={bool(value[ArrivalSave]),bool(value[CombatSave]),bool(value[ExitSave]),bool(value[TimerSave]),
            value[Period],value[AutoMax],value[QuickMax]};
    }
    bool write(const Preferences& old)const;
};
Preferences settings;
int option(Option id){return settings.value[id];}
} // namespace refit
