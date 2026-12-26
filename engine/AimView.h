// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace refit {
// Some translations supply combat-log phrases ("в правую руку") to the
// aiming panel. Match only known anatomical names, never an alias or row
// number alone. Keep custom creatures' names and unknown locations intact.
struct PartName {
    Phrase title;
    const char *other="",*also="";
};
constexpr PartName anatomy[]={
    {{"Голова","Head"},"голову"},
    {{"Глаза","Eyes"}},
    {{"Глаза?","Eyes?"},"глаза(?)"},
    {{"Торс","Torso"}},
    {{"Туловище","Body"}},
    {{"Правая рука","Right arm"},"правую руку","правюю руку"},
    {{"Левая рука","Left arm"},"левую руку","левюю руку"},
    {{"Правая нога","Right leg"},"правую ногу"},
    {{"Левая нога","Left leg"},"левую ногу"},
    {{"Пах","Groin"},"паховую область"},
    {{"Левая лапа","Left paw"},"левую лапу"},
    {{"Правая лапа","Right paw"},"правую лапу"},
    {{"Левое щупальце","Left tentacle"}},
    {{"Правое щупальце","Right tentacle"}},
    {{"Левая ступня","Left foot"},"левую ступню"},
    {{"Правая ступня","Right foot"},"правую ступню"},
    {{"Левый коготь","Left claw"}},
    {{"Правый коготь","Right claw"}},
    {{"Задняя нога","Hind leg"},"заднюю ногу","Rear leg"},
    {{"Передняя нога","Foreleg"},"переднюю ногу","Front leg"},
    {{"Задняя лапа","Hind paw"},"заднюю лапу","заднюю лапку"},
    {{"Передняя лапа","Forepaw"},"переднюю лапу","переднюю лапку"},
    {{"Хвост","Tail"}},
    {{"Грудь","Chest"}},
    {{"Вымя","Udder"}},
    {{"Ноги","Legs"}},
    {{"Задние ноги","Rear legs"},"Hind legs"},
    {{"Передние ноги","Front legs"}},
    {{"Мозг","Brain"}},
    {{"Клешня","Pincer"},"клешню"},
    {{"Панцирь","Carapace"}},
    {{"Скорлупа","Shell"},"скорлупу"},
    {{"Щупальца","Tentacles"}},
    {{"Жало","Stinger"}},
    {{"Усики","Antennae"}},
    {{"Усы","Feelers"}},
    {{"Крылья","Wings"}},
    {{"Брюшко","Abdomen"}},
    {{"Заднегрудь","Metathorax"}},
    {{"Хвататель","Grasper"},"хватательную конечность","Grasping limb"},
    {{"Стебель","Stem"}},
    {{"Основание","Base"}},
    {{"Главный стебель","Main stem"},"центральный стебель","Central stem"},
    {{"Корни","Roots"}},
    {{"Низ туловища","Lower body"},"нижнюю часть туловища","Lower torso"},
    {{"Рот","Mouth"}},
    {{"Передний рот","Front mouth"}},
    {{"Воздушный мешок","Air sac"}},
    {{"Нервный центр","Nerve center"}},
    {{"Яйцеклад","Ovipositor"}},
    {{"Процессор","Processor"},"CPU"},
    {{"Манипулятор","Manipulator"}},
    {{"Корпус","Chassis"},"Hull"},
    {{"Двигатель","Engine"},"Motor"},
    {{"Сенсоры","Sensors"}},
    {{"Регулятор","Regulator"}},
    {{"Привод оружия","Weapon servo"},"сервопривод оружия"},
    {{"Главный привод","Main servo"},"основной серводвигатель"},
    {{"Ракетная рука","Rocket arm"},"руку с ракетой"},
    {{"Орудийная рука","Gun arm"},"руку со стволом"},
    {{"Неизвестно","Unknown"}}
};
Str aimCaption(const Str& name,int choice){
    constexpr int defaultLabel[]={0,1,5,7,3,9,6,8};
    auto key=normalized(name);
    if(key.empty() && unsigned(choice)<8)return anatomy[defaultLabel[choice]].title();
    if(name.size()>2 && name[1]==' ' && upper(name.substr(0,1))=="В")key=normalized(name.substr(2));
    if(!key.empty())for(auto& part:anatomy){
        if(key==normalized(part.title.ru) || key==normalized(part.title.en) ||
            (*part.other && key==normalized(part.other)) || (*part.also && key==normalized(part.also)))
            return part.title();
    }
    return name;
}
struct AimView final :View {
    static constexpr int location[8]={0,6,2,4,3,7,1,5};
    int native=-1,result=-1,select=4;
    bool open=false,skip=false;
    Obj* target=nullptr;
    int chance[8]{};
    Str names[8];
    int captured=0;
    Frame figure;
    int junction[8]{};
    void note(int x,int y,int value){
        // The original renderer has already evaluated perks, range, light,
        // armor and any installed chance hooks. Collect the final values.
        static const int rows[4]={36,102,165,230};
        for(int row=0;row<4;++row)if(rows[row]==y && (x==33 || x==453)){
            if(x==33 && !row){captured=0;skip=false;result=-1;}
            int slot=row+(x==453?4:0);
            chance[slot]=limit(value,-1,100);captured|=1<<slot;return;
        }
    }
    Rect layout()const override{return {0,0,728,404};}
    int source()const override{return native;}
    bool available()const override{return target && captured==255 && lookup(native);}
    void init()override{
        select=4;result=-1;
        auto& c=ui.background;c.body({0,0,c.w,c.h});
        for(int i=0;i<8;++i){
            auto* text=game::combat_get_loc_name(target,location[i]);
            names[i]=aimCaption(label(text),i);
        }
        figure={};
        // Ask the art manager for the same called-shot picture and alias.
        // The native window may already have long translated hit labels
        // printed over the right edge of the image.
        const auto& diagram=sprites.get(game::art_id(1,target->artFid&0xfff,64,0,0));
        if(diagram.width==170 && diagram.height==225)figure=diagram;
        c.metal({16,57,696,282});
        c.plate({240,57,248,282});
        Byte glass=figure.data.empty()?black:figure.data[figure.width*12+8];
        c.fill({247,63,233,268},glass);
        c.rim({246,62,235,270},ink,ash);
        if(!figure.data.empty())
            c.patch(figure,{0,0,170,225},{270,73,187,248});
        else c.fit(bodyArt(target),{272,76,184,242},220,3);
        // Four independent wires on either side. Some creatures' leads stop
        // several pixels short of the image border. Match locally to avoid
        // borrowing the next row's junction, then bridge just that gap.
        static const int defaultY[]={89,162,231,303};
        for(int i=0;i<8;++i){
            const bool right=i>=4;
            const int row=defaultY[i%4];
            int y=row,gap=0,best=19;
            if(!figure.data.empty())for(int scan=2;scan<figure.height-2;++scan){
                int pixelY=73+(scan*248+figure.height-1)/figure.height;
                int distance=std::abs(row-pixelY);
                if(distance>=best)continue;
                int run=0;
                for(int j=0;j<13;++j){
                    int x=right?figure.width-j-1:j;
                    run=figure.data[scan*figure.width+x]!=glass?run+1:0;
                    if(run<3)continue;
                    best=distance;y=pixelY;gap=(j-2)*187/figure.width+1;break;
                }
            }
            junction[i]=y;
            c.line(right?457-gap:247,y,right?479:269+gap,y,green);
        }
        c.screw(249,62);c.screw(463,62);c.screw(249,315);c.screw(463,315);
        for(int side=0;side<2;++side){
            c.glass({side?480:17,56,231,284});
        }
    }
    static const char* attackVerb(long type){
        if(type==4)return tr("Выстрел","Fire");
        if(type==3)return tr("Бросок","Throw");
        return tr("Удар","Strike");
    }
    void draw()override{
        auto& c=canvas();
        ui.header({17,17,694,36},tr("ПРИЦЕЛ    /    ","AIM    /    ")+nameOf(target));
        int chosen=ui.over.v==Verb::AimPart?ui.over.n:select;
        TextSize fit(std::min(textPercent,125));
        for(int i=0;i<8;++i){
            int side=i/4,row=i%4,x=side?495:32,y=72+row*64;
            bool hot=i==chosen;Rect r{x,y,201,58};
            Byte tone=chance[i]<=0?red:chance[i]<35?amber:green;
            if(hot){
                c.fill(r,olive);c.dim(r.inner(1));c.rim(r,soft,olive);
                c.decal(83,side?x-6:x+201,y+26);
            }
            int knob=side?x+145:x+5;
            c.slit({knob,y+15,52,26});
            if(chance[i]>0){
                int digits=chance[i]>=100?3:2;
                counter(c,knob+(digits==3?6:10),y+20,chance[i],digits,chance[i]<35?1:0);
                c.text({knob+30,y+16,19,23},"%",tone,1);
            }else c.text({knob+4,y+17,44,21},"--",amber,1);
            int sx=side?x+7:x+63;
            c.text({sx,y+3,133,26},names[i],hot?cream:tone,side?2:0);
            c.line(sx,y+31,sx+133,y+31,hot?green:olive,true);
            c.text({sx,y+32,133,20},"["+num(i+1)+"]",hot?amber:brass,side?2:0);
            ui.add(r,{Verb::AimPart,i},names[i]+"    "+(chance[i]>0?num(chance[i])+"%":"--"));
            if(hot){
                int by=junction[i];
                c.decal(84,side?471:252,by-2);
            }
        }
        Arm hand;hand.read(activeHand());
        int cost=game::item_w_mp_cost(player(),hand.current().hit,1);
        ui.keycap({19,347,142,36},{Verb::Close},tr("Отмена","Cancel"),tr("Отмена    [Esc]","Cancel    [Esc]"));
        c.slit({169,348,375,34});
        c.text({180,349,353,32},hand.name+"    /    "+num(cost)+tr(" ОД"," AP"),soft,1);
        auto subtype=hand.it?game::item_w_subtype(hand.it,hand.current().hit):1;
        ui.push({551,347,156,36},{Verb::AimPart,chosen,1},attackVerb(subtype),tr("Выбрать    [Enter]","Select    [Enter]"));
    }
    void choose(int n){if(result<0 && unsigned(n)<8){select=n;result=n;ui.lock=true;}}
    void close()override{result=27;ui.lock=true;}
    void click(Act a,Event e,bool)override{
        if(e.code){close();return;}
        if(a.v==Verb::AimPart)choose(a.n);
    }
    void hover(Act a)override{if(a.v==Verb::AimPart)select=a.n;}
    void scroll(Act,int by)override{select=(select+by+8)%8;ui.over={};}
    void key(Event e)override{
        if(e.code==DIK_ESCAPE)close();
        if(e.code>=DIK_1 && e.code<=DIK_8)choose(e.code-DIK_1);
        if(e.code==DIK_RETURN || e.code==DIK_SPACE)choose(select);
        if(e.code==DIK_UP || e.code==DIK_DOWN || e.code==DIK_LEFT || e.code==DIK_RIGHT){
            ui.over={};ui.tip.clear();
            if(e.code==DIK_UP || e.code==DIK_DOWN)select=(select&4)+((select+(e.code==DIK_UP?3:1))%4);
            else select^=4;
        }
    }
};
AimView aimView;
#ifndef REFIT_PREVIEW
static void __stdcall shotNumber(Byte* dest,int pitch,int value){
    if(pitch!=504)return;
    auto* w=lookup(world::getInt(0x56D374));
    if(!w || !w->surface || w->width!=504 || w->height!=309)return;
    auto index=uintptr_t(dest)-uintptr_t(w->surface);
    if(index<504*309)aimView.note(int(index%504),int(index/504),value);
}
static __declspec(naked) void shotMeterCall(){
    __asm {
        pushad
        push ebx
        push edx
        push eax
        call shotNumber
        popad
        jmp fo::funcoffs::print_tohit_
    }
}
extern bool inFrame;
void startScreen(Screen k);
void detach(bool restore);
long __stdcall shotScreen(){
    auto& view=aimView;
    if(!enabled || deck.off || view.skip || view.captured!=255)return game::get_input();
    if(!view.open){
        if(ui.kind!=Screen::None || inFrame)return game::get_input();
        view.target=reinterpret_cast<Obj*>(world::getInt(0x56D370));
        view.native=world::getInt(0x56D374);
        if(!view.available())return game::get_input();
        deck.leave(true);view.open=true;startScreen(Screen::Aim);
        if(current!=&view){view.skip=true;view.open=false;return game::get_input();}
    }
    auto original=game::get_input();
    if(current!=&view){view.skip=true;view.open=false;return original;}
    if(world::game_user_wants_to_quit || original==27)view.result=27;
    if(view.result<0)return -1;
    int result=view.result;
    view.open=false;view.captured=0;view.target=nullptr;
    if(diagnostics)trace("aim result="+num(result));
    detach(false);
    return result;
}
REFIT_INPUT_POLL(shotPoll,shotScreen)
void installAim(){
    if(atCall(0x42645D,fo::funcoffs::print_tohit_) && atCall(0x4264EA,fo::funcoffs::print_tohit_) &&
        atCall(0x426578,fo::funcoffs::get_input_)){
        sfall::HookCalls(shotMeterCall,{0x42645D,0x4264EA});
        sfall::HookCall(0x426578,shotPoll);
    }
}
#endif
} // namespace refit
