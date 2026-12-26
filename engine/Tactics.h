// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace refit {
// These are per-companion settings in Fallout's existing AI packet. The
// party's capability mask still governs every choice. Never write a value
// to a shared preset or switch to Custom just because the player read it.
struct TacticRule {
    Phrase title;
    int count;
    Phrase names[6];
    decltype(&game::ai_get_disposition) value;
    decltype(&game::ai_set_disposition) apply;
    decltype(&game::partyMemberHasAIDisposition) available;
    bool accepts(Obj* who,int n)const{
        return n>=0 && n<count && (available(who,n)&1);
    }
    Str caption(int n)const{
        return n>=0 && n<count?names[n]():tr("По умолчанию","Default");
    }
};
constexpr TacticRule rules[]={
    {{"Стрельба очередями","Burst fire"},5,{
        {"Без ограничений","Always"},
        {"Иногда, даже с риском","Sometimes, even at risk"},
        {"Убедиться в безопасности","Only if safe"},
        {"Стрелять с осторожностью","Be careful"},
        {"Без риска для своих","No risk to allies"}},
        game::ai_get_burst_value,game::ai_set_burst_value,game::partyMemberHasAIBurstValue},
    {{"Отступление","Retreat"},6,{
        {"При малейшей угрозе","As soon as threatened"},
        {"При лёгком ранении","Lightly wounded"},
        {"При потере крови","Bleeding"},
        {"При тяжёлом ранении","Badly hurt"},
        {"В критическом состоянии","Critically wounded"},
        {"Никогда","Never"}},
        game::ai_get_run_away_value,game::ai_set_run_away_value,game::partyMemberHasAIRunAwayValue},
    {{"Оружие","Weapon"},6,{
        {"Без предпочтений","No preference"},
        {"Только ближний бой","Melee only"},
        {"Сначала ближний бой","Prefer melee"},
        {"Сначала дальний бой","Prefer ranged"},
        {"Только дальний бой","Ranged only"},
        {"Без оружия","Unarmed"}},
        game::ai_get_weapon_pref_value,game::ai_set_weapon_pref_value,game::partyMemberHasAIWeaponPrefValue},
    {{"Дистанция","Distance"},5,{
        {"Рядом со мной","Stay close to me"},
        {"Вперёд к врагу","Charge"},
        {"Издалека","Snipe"},
        {"На своё усмотрение","Use own judgment"},
        {"Держать позицию","Hold position"}},
        game::ai_get_distance_pref_value,game::ai_set_distance_pref_value,game::partyMemberHasAIDistancePrefValue},
    {{"Выбор цели","Target"},5,{
        {"Тот, кто нападает на меня","Whoever attacks me"},
        {"Самый сильный","Strongest"},
        {"Самый слабый","Weakest"},
        {"На своё усмотрение","Use own judgment"},
        {"Ближайший","Closest"}},
        game::ai_get_attack_who_value,game::ai_set_attack_who_value,game::partyMemberHasAIAttackWhoValue},
    {{"Препараты","Chems"},5,{
        {"Не использовать","None"},
        {"Стимулятор при ранении","Stims for minor wounds"},
        {"При тяжёлом ранении","Stims for severe wounds"},
        {"Иногда любые","Any, occasionally"},
        {"Любые в любое время","Any, as needed"}},
        game::ai_get_chem_use_value,game::ai_set_chem_use_value,game::partyMemberHasAIChemUseValue}
};
struct CompanionTactics {
    static constexpr int presets=5,count=sizeof(rules)/sizeof(*rules);
    static constexpr int specialArmor=0x10000A1; // original armor exception
    bool active=false;
    int setting=-1,focus=0;
    static Obj* member(int id){
        auto* p=world::dialog_target;
        return p && world::dialog_target_is_party && !inFight() && p!=player() &&
            isMember(p) && p->id==id && stat(p,7)>0?p:nullptr;
    }
    static bool canSet(Obj* p,int n){
        return p && unsigned(n)<presets && (game::partyMemberHasAIDisposition(p,n)&1);
    }
    bool open(int actor){
        auto* p=member(actor);
        if(!p)return false;
        active=true;setting=-1;focus=limit(int(game::ai_get_disposition(p)),0,presets-1);
        ui.status.clear();ui.previous={};ui.dirty=true;return true;
    }
    void back(){
        if(setting>=0){focus=presets+setting;setting=-1;}
        else active=false;
        ui.status.clear();ui.previous={};ui.dirty=true;
    }
    static void outfit(Obj* p,bool suit){
        if(suit && p->protoId==specialArmor)return;
        auto* prior=gear(p,suit?0:1);
        // The engine's weapon search excludes the right hand. Use the
        // original search, but do not discard a usable item on failure.
        if(!suit && prior && game::inven_unwield(p,1))return;
        auto* it=suit?game::ai_search_inven_armor(p):game::ai_search_inven_weap(p,0,nullptr);
        if(!it || !contains(p,it) || game::item_get_type(it)!=(suit?armor:weapon) ||
            !wieldSingle(p,it,!suit)){
            if(!suit && prior && !gear(p,1) && contains(p,prior))wieldSingle(p,prior,true);
            ui.message(suit?tr("Лучшей брони нет","No better armor available"):tr("Нет подходящего оружия","No suitable weapon"));
            return;
        }
        if(!suit && game::item_w_max_ammo(it)>it->item.charges){
            int choice=ammoChoice(it,cartridges(p,it));
            if(choice<0){
                auto note=nameOf(p)+tr("   Выберите тип патронов","   Choose an ammo type");
                logbook.add(note,amber);ui.message(note);return;
            }
            if(choice>0)loadGun(p,1,choice,true);
        }
        ui.message(tr("Экипировано   ","Equipped   ")+nameOf(it));
    }
    void apply(int actor,Act a){
        auto* who=member(actor);
        if(!active || !who)return;
        int n=a.n;
        auto mode=game::ai_get_disposition(who);
        if(a.v==Verb::AutoEquip && unsigned(n)<2)outfit(who,n==1);
        if(a.v==Verb::Disposition && canSet(who,n)){
            if(mode!=n && game::ai_set_disposition(who,n)!=0)return;
            setting=-1;focus=n;
            ui.message(tr("Поведение   ","Behavior   ")+Str(dispositions[n]));
        }
        if(a.v==Verb::Tactic && unsigned(n)<count && mode==0 && canSet(who,0)){
            setting=n;
            focus=limit(int(rules[n].value(who)),0,rules[n].count-1);
            ui.status.clear();
        }
        if(a.v==Verb::TacticValue && unsigned(setting)<count && setting==a.pane && mode==0 && canSet(who,0)){
            auto& rule=rules[setting];
            if(rule.accepts(who,n) && rule.apply(who,n)==0){
                back();ui.message(Str(rule.title())+"    "+rule.caption(rule.value(who)));
            }
        }
        ui.dirty=true;
    }
    void key(int actor,int key){
        auto* p=member(actor);
        if(!p){active=false;return;}
        if(key==DIK_ESCAPE){back();return;}
        if(key==DIK_W || key==DIK_A){apply(actor,{Verb::AutoEquip,key==DIK_A});return;}
        if(key==DIK_LEFT || key==DIK_RIGHT || key==DIK_TAB){
            if(setting>=0){back();return;}
            if(game::ai_get_disposition(p)==0)focus=focus>=presets?0:presets;
            return;
        }
        int first=setting<0 && focus>=presets?presets:0;
        int total=setting>=0?rules[setting].count:first?count:presets;
        if(key==DIK_UP || key==DIK_DOWN)
            focus=first+(focus-first+(key==DIK_UP?-1:1)+total)%total;
        if(key==DIK_RETURN){
            if(setting>=0)apply(actor,{Verb::TacticValue,focus,setting});
            else if(first)apply(actor,{Verb::Tactic,focus-first});
            else apply(actor,{Verb::Disposition,focus});
        }
    }
    void draw(Obj* p,Rect info)const{
        auto& c=canvas();
        TextSize normal(100);
        int x=info.x+2,y=info.y-3,w=info.w-4;
        auto row=[&](int i,const Str& a,const Str& b){
            int dx=w*42/100;
            c.text({x,y+i*20,dx,20},a,olive);
            c.text({x+dx,y+i*20,w-dx,20},b,green,2,true);
        };
        row(0,tr("Здоровье","Health"),statsPair(p->critter.health,stat(p,7))+tr("    КБ ","    AC ")+num(stat(p,9)));
        row(1,tr("Нагрузка","Load"),statsPair(burden(p),stat(p,12))+tr("    ОД ","    AP ")+num(stat(p,8)));
        int skill=game::partyMemberSkill(p);
        if(unsigned(skill)<fo::SKILL_count)row(2,tr("Лучший навык","Best skill"),abilityName(skill));
        c.line(x,y+64,x+w,y+64,88,true);
        for(int i=0;i<2;i++){
            auto* it=gear(p,i?0:1);
            Rect r{x,y+68+42*i,w,41};
            c.text({x,r.y,w-82,17},i?tr("Броня","Armor"):tr("Оружие","Weapon"),olive);
            c.text({x,r.y+17,w-82,21},it?nameOf(it):i?tr("Без брони","No armor"):tr("Без оружия","Unarmed"),it?cream:sand,0,true);
            if(it)itemIcon(describe(p,it),{r.right()-79,r.y,76,39});
        }
        int right=c.w-74,toolbar=right-98,unit=toolbar/4;
        ui.keycap({50,246,unit-3,28},{Verb::Order},tr("К ответам  [T]","Replies  [T]"));
        ui.keycap({50+unit,246,unit-3,28},{Verb::AutoEquip,0},tr("Лучшее оружие","Best weapon"),
            tr("Подобрать оружие из рюкзака  [W]","Choose a weapon from the pack  [W]"));
        ui.keycap({50+unit*2,246,unit-3,28},{Verb::AutoEquip,1},tr("Лучшая броня","Best armor"),
            tr("Подобрать броню из рюкзака  [A]","Choose armor from the pack  [A]"),false,p->protoId!=specialArmor);
        // The Exchange button is shared with the main dialogue.
        int start=282,room=c.h-326,gap=14,wide=right-94;
        int left=wide*31/100,base=50+left+gap,span=wide-left-gap;
        int mode=game::ai_get_disposition(p);
        auto outline=[&](Rect cell,int n){
            if(focus==n)c.rim(cell.inner(1),brass,olive);
        };
        int pitch=room/presets;
        for(int n=0;n<presets;++n){
            Rect cell{50,start+n*pitch,left,pitch-2};
            bool ok=canSet(p,n);
            ui.keycap(cell,{Verb::Disposition,n},dispositions[n],ok?
                (n?tr("Готовое поведение спутника","Use this companion preset"):tr("Задать параметры самому","Set individual preferences")):
                tr("Недоступно этому спутнику","Unavailable for this companion"),mode==n,ok);
            if(setting<0)outline(cell,n);
        }
        if(setting<0){
            int line=room/count,tab=span*40/100;
            bool custom=mode==0 && canSet(p,0);
            for(int i=0;i<count;++i){
                auto& rule=rules[i];
                int t=start+i*line;
                Rect cell{base+tab,t,span-tab,line-2};
                c.text({base,t,tab-6,line-2},rule.title(),brass,0,true);
                auto label=rule.caption(rule.value(p));
                if(custom){
                    ui.keycap(cell,{Verb::Tactic,i},label,tr("Выбрать значение","Set preference"));
                    outline(cell,presets+i);
                }else{
                    c.slit(cell);c.text(cell.inner(3),label,soft,1,true);
                }
            }
        }else{
            auto& rule=rules[setting];
            int line=room/rule.count,tab=span*38/100,activeValue=rule.value(p);
            c.text({base,start,tab-6,line},rule.title(),brass,0,true);
            ui.keycap({base,start+line,tab-9,line-2},{Verb::Back},tr("Назад  [Esc]","Back  [Esc]"));
            for(int i=0;i<rule.count;++i){
                bool enabled=mode==0 && canSet(p,0) && rule.accepts(p,i);
                Rect cell{base+tab,start+i*line,span-tab,line-2};
                ui.keycap(cell,{Verb::TacticValue,i,setting},rule.caption(i),
                    enabled?"":tr("Этот спутник не поддерживает такой вариант","Unavailable for this companion"),i==activeValue,enabled);
                outline(cell,i);
            }
        }
        c.slit({50,c.h-41,wide,27});
        Str line=ui.status.empty()?(setting>=0?Str(rules[setting].title()):
            mode==0?tr("Поведение в бою под управлением ИИ","Applied when the AI controls combat"):
            canSet(p,0)?tr("Выберите особое поведение, чтобы изменить параметры","Choose Custom to edit individual settings"):
            tr("Поведение под управлением ИИ","Behavior under AI control")):ui.status;
        c.text({54,c.h-39,wide-8,23},line,ui.status.empty()?sand:green,1,true);
    }
};
} // namespace refit
