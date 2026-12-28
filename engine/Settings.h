// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace refit {
// All values stay in the dialog's working copy until Apply. Native preferences
// pass through PrefEnd_ for the original volume, palette and AI updates.
enum Section { Play, Graphics, Sounds, Display, Controls, Combat, Party, Saves, Sections };
constexpr Captions<8> groupNames={{Phrase{"Игровой процесс","Gameplay"},Phrase{"Графика и разрешение","Graphics and resolution"},Phrase{"Звук","Sound"},Phrase{"Интерфейс","Interface"},Phrase{"Управление","Controls"},Phrase{"Бой","Combat"},Phrase{"Спутники","Companions"},Phrase{"Сохранения","Saved games"}}};
enum Option {
    Difficulty, Running, Violence, Language, GameSpeed, FastDoors, AutoKeys,
    Resolution, Windowed, Brightness, WorldScale, MouseScale,
    Master, Music, Effects, Voice, Subtitles,
    UiLanguage, WindowScale, FontScale, SpeechScale, BeltMode, ReadSpeed, Hints, ItemGlow, OutlineMode, GroundColor, CorpseColor, ContainerColor, DoorColor, LiftColor, DeviceColor,
    Scheme, ScrollRate, EdgeScroll, Follow, MouseSpeed,
    FightDifficulty, FightSpeed, PlayerSpeed, EnemyGlow, CombatLog, CombatLooks, Taunts, DamageNumbers, SmartCamera, Forecast, Initiative, AutoEnd,
    DirectControl, Portraits, ClearPath, KeepClose, AutoReload,
    ArrivalSave, CombatSave, ExitSave, TimerSave, Period, QuickMax, AutoMax, OptionCount
};
enum Store { RefitSetting, EngineInt, EngineReal, EngineVolume, SfallInitial, HrpFile, KeyboardScheme, SfallParty };
struct OptionDef {
    Section section;
    const char* key;
    Phrase title;
    int low,high,step,initial;
    Store store=RefitSetting;
    DWORD address=0;
    Phrase values{};
    Phrase advice{};
};
constexpr Phrase colors={"Нет|Зеленый|Янтарный|Белый|Красный|Синий|Бирюзовый","Off|Green|Amber|White|Red|Blue|Cyan"};
constexpr Phrase scales={"Авто|100%|125%|150%|175%|200%","Auto|100%|125%|150%|175%|200%"};
constexpr Phrase fonts={"Авто|100%|110%|125%|150%","Auto|100%|110%|125%|150%"};
constexpr int sizes[]={100,100,125,150,175,200};
constexpr int fontSizes[]={100,100,110,125,150,175,200};
constexpr int resolutions[][2]={{0,0},{800,600},{1024,768},{1280,720},{1280,800},{1366,768},{1440,800},{1600,900},{1920,1080},{1920,1200},{2560,1440},{3440,1440},{3840,2160}};
constexpr OptionDef optionDefs[]={
    {Play,"game_difficulty",Phrase{"Сложность игры","Game difficulty"},0,2,1,1,EngineInt,0x6639BC,Phrase{"Легко|Нормально|Сложно","Easy|Normal|Hard"}},
    {Play,"running",Phrase{"Всегда бежать","Always run"},0,1,1,1,EngineInt,0x663998},
    {Play,"violence_level",Phrase{"Жестокость","Violence level"},0,3,1,3,EngineInt,0x6639B8,Phrase{"Нет|Минимум|Обычно|Максимум","None|Minimal|Normal|Maximum"}},
    {Play,"language_filter",Phrase{"Фильтр брани","Language filter"},0,1,1,0,EngineInt,0x663978},
    {Play,"SpeedMultiInitial",Phrase{"Скорость игры","Game speed"},25,1000,25,100,SfallInitial,0,"",Phrase{"Скорость sfall при запуске. Цифровой блок по-прежнему меняет ее в игре.","Initial sfall speed. You can still change it with the number pad in game."}},
    {Play,"Doors",Phrase{"Открывать двери по пути","Open doors along your path"},0,1,1,1,RefitSetting,0,"",Phrase{"Только обычные незапертые двери вне боя.","Only ordinary unlocked doors outside combat."}},
    {Play,"Keys",Phrase{"Использовать подходящий ключ","Use matching keys"},0,1,1,1},
    {Graphics,"Resolution",Phrase{"Разрешение","Resolution"},0,12,1,0,HrpFile},
    {Graphics,"WINDOWED",Phrase{"Оконный режим","Windowed mode"},0,1,1,1,HrpFile},
    {Graphics,"brightness",Phrase{"Яркость","Brightness"},100,118,1,100,EngineReal,0x6638D0},
    {Graphics,"WorldScale",Phrase{"Приближение мира","World zoom"},0,5,1,0,RefitSetting,0,scales,Phrase{"Колесо мыши меняет приближение в игре. Размер панелей сохраняется.","Use the wheel to zoom in game. Interface size stays the same."}},
    {Graphics,"MouseScale",Phrase{"Размер курсора","Cursor size"},0,5,1,0,RefitSetting,0,scales},
    {Sounds,"master_volume",Phrase{"Общая громкость","Master volume"},0,100,5,68,EngineVolume,0x663980},
    {Sounds,"music_volume",Phrase{"Музыка","Music"},0,100,5,68,EngineVolume,0x663990},
    {Sounds,"sndfx_volume",Phrase{"Эффекты","Sound effects"},0,100,5,68,EngineVolume,0x663970},
    {Sounds,"speech_volume",Phrase{"Речь","Speech"},0,100,5,68,EngineVolume,0x66397C},
    {Sounds,"subtitles",Phrase{"Субтитры","Subtitles"},0,1,1,1,EngineInt,0x663974},
    {Display,"InterfaceLanguage",Phrase{"Язык интерфейса","Interface language"},0,2,1,AutoLocale,RefitSetting,0,
        Phrase{"Авто|Русский|English","Auto|Russian|English"},
        Phrase{"Меняет подписи Refit. Текст игры и диалоги сохраняют язык своей установки.",
               "Changes Refit labels. In-game content and dialogue keep their installed language."}},
    {Display,"UiScale",Phrase{"Окна и панели","Windows and panels"},0,5,1,0,RefitSetting,0,scales,Phrase{"Размер ограничен доступным местом. Авто подбирает масштаб по экрану.","Limited by screen size. Auto fits the interface to the screen."}},
    {Display,"FontScale",Phrase{"Основной текст","Main text"},0,4,1,0,RefitSetting,0,fonts},
    {Display,"SpeechScale",Phrase{"Текст диалогов","Dialogue text"},0,6,1,0,RefitSetting,0,
        Phrase{"Авто|100%|110%|125%|150%|175%|200%","Auto|100%|110%|125%|150%|175%|200%"},
        Phrase{"Авто удваивает размер букв в репликах, ответах и истории разговора.",
               "Auto doubles the lettering in speech, replies and dialogue history."}},
    {Display,"Belt",Phrase{"Быстрые слоты справа","Quick slots on the right"},0,2,1,0,RefitSetting,0,Phrase{"Авто|Все 10|Свёрнуты","Auto|All 10|Collapsed"},Phrase{"Авто показывает только назначенные слоты и сохраняет их номера. Клавиши работают и при свёрнутой панели.","Auto shows assigned slots with their original numbers. Hotkeys also work when the panel is collapsed."}},
    {Display,"text_base_delay",Phrase{"Время показа текста","Text duration"},100,600,50,350,EngineReal,0x6638E0},
    {Display,"Hints",Phrase{"Задержка подсказок","Tooltip delay"},100,1200,50,400},
    {Display,"item_highlight",Phrase{"Выделение предметов","Item highlights"},0,1,1,1,EngineInt,0x6639A4},
    {Display,"OutlineMode",Phrase{"Подсветка объектов","Highlight objects"},0,2,1,2,RefitSetting,0,Phrase{"Удержание|Переключение|Оба режима","Hold|Toggle|Both"},Phrase{"Короткое нажатие переключает подсветку. Удержание временно включает ее.","Tap to toggle highlighting. Hold for a temporary highlight."}},
    {Display,"Ground",Phrase{"Предметы на земле","Ground items"},0,6,1,1,RefitSetting,0,colors},
    {Display,"Corpse",Phrase{"Тела с добычей","Bodies with loot"},0,6,1,2,RefitSetting,0,colors},
    {Display,"Container",Phrase{"Контейнеры","Containers"},0,6,1,3,RefitSetting,0,colors},
    {Display,"Door",Phrase{"Двери и переходы","Doors and exits"},0,6,1,6,RefitSetting,0,colors},
    {Display,"Lift",Phrase{"Лестницы и лифты","Stairs and elevators"},0,6,1,6,RefitSetting,0,colors},
    {Display,"Device",Phrase{"Терминалы и устройства","Terminals and devices"},0,6,1,5,RefitSetting,0,colors},
    {Controls,"Profile",Phrase{"Раскладка","Key bindings"},0,2,1,0,KeyboardScheme,0,Phrase{"Современная|Классическая|Своя","Modern|Classic|Custom"},Phrase{"Выберите действие ниже и нажмите сочетание. Backspace снимает назначение.","Select an action below and press a key combination. Backspace clears it."}},
    {Controls,"PanSpeed",Phrase{"Скорость камеры","Camera speed"},1,10,1,5},
    {Controls,"EdgeScroll",Phrase{"Прокрутка у края экрана","Edge scrolling"},0,1,1,1},
    {Controls,"Follow",Phrase{"Следовать за героем","Follow player"},0,1,1,0},
    {Controls,"mouse_sensitivity",Phrase{"Чувствительность мыши","Mouse sensitivity"},100,250,10,100,EngineReal,0x6638E8},
    {Combat,"combat_difficulty",Phrase{"Сложность боя","Combat difficulty"},0,2,1,1,EngineInt,0x6639B4,Phrase{"Легко|Нормально|Сложно","Easy|Normal|Hard"}},
    {Combat,"combat_speed",Phrase{"Скорость анимаций","Animation speed"},0,50,1,0,EngineInt,0x66399C},
    {Combat,"player_speedup",Phrase{"Ускорять и свои действия","Speed up player actions"},0,1,1,0,EngineInt,0x663984},
    {Combat,"target_highlight",Phrase{"Подсветка целей","Target highlighting"},0,2,1,1,EngineInt,0x6639B0,Phrase{"Нет|При наведении|Всегда","Off|On hover|Always"}},
    {Combat,"combat_messages",Phrase{"Боевые сообщения","Combat messages"},0,1,1,1,EngineInt,0x6639AC,Phrase{"Кратко|Подробно","Brief|Verbose"}},
    {Combat,"combat_looks",Phrase{"Описание противника","Enemy descriptions"},0,1,1,1,EngineInt,0x6639C0},
    {Combat,"combat_taunts",Phrase{"Реплики в бою","Combat taunts"},0,1,1,1,EngineInt,0x663988},
    {Combat,"Damage",Phrase{"Числа урона","Damage numbers"},0,1,1,1},
    {Combat,"SmartCamera",Phrase{"Следить за важными действиями","Follow important actions"},0,1,1,1},
    {Combat,"Forecast",Phrase{"Путь и затраты ОД","Path and AP cost"},0,1,1,1},
    {Combat,"Initiative",Phrase{"Очередь ходов","Turn order"},0,1,1,1},
    {Combat,"EndTurn",Phrase{"Автоматически завершать ход","Auto end turn"},0,1,1,1,RefitSetting,0,"",Phrase{"Когда нет очков действий, бонусного движения и доступных бесплатных действий.","End your turn when you run out of AP, bonus movement and free actions."}},
    {Party,"Mode",Phrase{"Управление в бою","Combat control"},0,2,1,2,SfallParty,0,Phrase{"Автономно|Указать цель|Полное","AI|Pick target|Full"}},
    {Party,"Portraits",Phrase{"Портреты и состояние","Portraits and status"},0,1,1,1},
    {Party,"ClearPath",Phrase{"Освобождать проход","Step out of the way"},0,1,1,1},
    {Party,"KeepClose",Phrase{"Следовать за героем","Follow player"},0,1,1,1},
    {Party,"AutoReload",Phrase{"Перезаряжать отряд после боя","Reload party after combat"},0,1,1,1,RefitSetting,0,"",Phrase{"При неоднозначном выборе патронов запись появится в журнале.","If there are several ammo types, skip reloading and leave a log entry."}},
    {Saves,"Arrival",Phrase{"При входе в локацию","On entering an area"},0,1,1,1},
    {Saves,"Fight",Phrase{"После боя","After combat"},0,1,1,1},
    {Saves,"Departure",Phrase{"Перед выходом на карту мира","Before entering the world map"},0,1,1,1},
    {Saves,"Timer",Phrase{"По таймеру","Timed autosave"},0,1,1,1},
    {Saves,"Minutes",Phrase{"Интервал","Interval"},1,120,1,15},
    {Saves,"Quick",Phrase{"Быстрых на прохождение","Quicksaves per game"},1,15,1,5},
    {Saves,"Auto",Phrase{"Автоматических на прохождение","Autosaves per game"},1,30,1,10}
};
static_assert(sizeof(optionDefs)/sizeof(optionDefs[0])==OptionCount,"All options have a descriptor");
Str partName(const char* values,int index){
    auto* p=values;
    for(int i=0;i<index;++i){auto* e=std::strchr(p,'|');if(!e)return {};p=e+1;}
    auto* q=std::strchr(p,'|');
    return q?Str(p,size_t(q-p)):Str(p);
}
#ifdef REFIT_PREVIEW
const Str& prefsPath=preview::prefsFile;
#else
const Str prefsPath=".\\RefitPrefs.ini";
#endif
const Str hrpPath=".\\f2_res.ini",enginePath=".\\ddraw.ini",partyPath=".\\mods\\sfall-mods.ini";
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
        if(*d.values())return partName(d.values(),n-d.low);
        if(i==Resolution)return num(n?resolutions[n][0]:initialW)+" x "+num(n?resolutions[n][1]:initialH);
        if(d.high==1)return n?tr("Вкл.","On"):tr("Выкл.","Off");
        if(i==Period)return num(n)+tr(" мин."," min");
        if(i==ReadSpeed)return num(n/100)+tr(",",".")+num(n%100/10)+tr(" с"," s");
        if(i==Hints)return num(n)+tr(" мс"," ms");
        if(i==GameSpeed || i==MouseSpeed || i==Brightness || d.store==EngineVolume)return num(n)+"%";
        return num(n);
    }
    void apply()const{
        setLocale(value[UiLanguage]);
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
