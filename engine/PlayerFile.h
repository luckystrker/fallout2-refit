// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace refit {
Str signedAmount(int n){return n>0?"+"+num(n):num(n);}
Str reportValue(int n,bool percent=false){return num(n)+(percent?"%":"");}
Str editorLine(int number){
    auto& file=world::editor_message_file;
    if(number<=0 || !file.nodes)return {};
    for(int i=0;i<file.numMsgs;++i)if(file.nodes[i].number==number)return label(file.nodes[i].message);
    return {};
}
struct CharacterCard {
    enum Source {Primary,Stat,Skill,Trait,Perk,Effect,Reputation,Kill};
    Source kind=Primary;
    int id=-1,picture=-1;
    Str title,amount,explanation;
    Byte tint=green;
    struct Fact {Str text,number;Byte tone;};
    std::vector<Fact> facts;
    int sum=0;
    void note(Str title,Str value={},Byte color=green){
        if(!title.empty())facts.push_back({std::move(title),std::move(value),color});
    }
    void base(Str reason,int value){
        note(reason,num(value),soft);
        sum+=value;
    }
    void change(Str reason,int value){
        if(!value)return;
        sum+=value;
        note(reason,signedAmount(value),value<0?red:green);
    }
    void finish(int actual){
        change(tr("Прочие поправки и пределы","Other modifiers and limits"),actual-sum);
    }
};
} // namespace refit
#include "AwardTerms.h"
#include "SourceFacts.h"
namespace refit {
struct PlayerFile {
    using Card=CharacterCard;
    enum Section {SkillsList,StatsList,Talents,Effects,Fame,Kills,SectionCount};
    std::vector<Card> groups[SectionCount];
    Card special[7];
    Obj* who=nullptr;
    std::array<int,fo::PERK_count> ranks{};
    Str title;
    int points=0,level=0,xp=0,nextLevel=-1;
    bool isPlayer=false;
    static bool asPercent(int id){return id==15 || id==16 || (id>=24 && id<=32);}
    Str statName(int n)const{
        if(n<0 || n>=fo::STAT_real_max_stat)return {};
        return term(world::stat_data[n].name,statLabels[n]);
    }
    const fo::PerkInfo& activePerk(int n)const{
        auto* p=sfall::RefitPerkInfo(n);
        return p?*static_cast<const fo::PerkInfo*>(p):world::perk_data[n];
    }
    void countPerk(Card& card,int n,int mod)const{
        if(n<0 || n>=fo::PERK_count || !ranks[n])return;
        Str reason=perkTitle(n);
        if(!reason.empty())card.change(reason,mod);
    }
    void currentBonuses(Card& info,int n)const{
        if(n==1 && (who->critter.damageFlags&fo::DAM_BLIND))info.change(tr("Травма глаз","Eye injury"),-5);
        if(n==8 && spare(who)<0)info.change(tr("Перегруз","Overloaded"),-(1+(-spare(who))/40));
        if(n==9 && inFight() && info.sum!=stat(who,n) && info.sum<stat(who,n))
            info.note(tr("В бою учитываются оставшиеся ОД","Uses remaining AP in combat"),{},brass);
        if(!isPlayer)return;
        if(n<7)countPerk(info,84+n,1);
        if(n==0 && who->critter.health<stat(who,7)/2)countPerk(info,79,1);
        if(n==3)for(int i:{1,2}){
            auto* item=gear(who,i);
            if(item && item->protoId==433){info.change(nameOf(item),1);break;}
        }
        if(n==7){
            constexpr int adjustment[]={2,4,-2,-4,2,4,-2,-4};
            for(int j=0;j<8;++j)countPerk(info,108+j,adjustment[j]);
        }
        if(n==24 || n==30)countPerk(info,ranks[74]?74:75,ranks[74]?5:10);
        if(n>=25 && n<=27)countPerk(info,ranks[76]?76:77,ranks[76]?5:10);
        if(n==31 || n==32)countPerk(info,78,10);
    }
    Card attribute(int n)const{
        auto& data=world::stat_data[n];
        int actual=stat(who,n);
        Card c={n<7?Card::Primary:Card::Stat,n,int(data.image),statName(n),reportValue(actual,asPercent(n)),statHelp(n)};
        int raw=game::stat_get_base_direct(who,n),base=game::stat_get_base(who,n);
        c.base(tr("Базовое значение","Base value"),raw);
        if(isPlayer)SourceFacts::traits(c,who,n,base-raw,false);
        else c.change(tr("Особенности","Traits"),base-raw);
        int before=c.sum;
        auto* vest=gear(who,0);
        fo::Proto* p=nullptr;
        int armorPerk=-1;
        if(vest && util::GetProto(vest->protoId,&p) && p->item.type==armor){
            auto& a=p->item.armor;
            if(n==9)c.change(nameOf(vest),a.armorClass);
            if(n>=17 && n<=23)c.change(nameOf(vest),a.damageThreshold[n-17]);
            if(n>=24 && n<=30)c.change(nameOf(vest),a.damageResistance[n-24]);
            armorPerk=a.perk;
            if(armorPerk>=0 && armorPerk<fo::PERK_count){
                auto& effect=activePerk(armorPerk);
                if(effect.stat==n)c.change(nameOf(vest),effect.statMod);
            }
        }
        for(int i=0;i<fo::PERK_count;++i)if(ranks[i] && i!=armorPerk){
            auto& perk=activePerk(i);
            if(perk.stat==n)countPerk(c,i,perk.statMod*ranks[i]);
        }
        // A script is free to add bonuses without identifying a source. Keep
        // that exact difference independent of the post-bonus clamps.
        c.change(tr("Другие действующие эффекты","Other active effects"),int(game::stat_get_bonus(who,n))-(c.sum-before));
        currentBonuses(c,n);
        c.finish(actual);
        return c;
    }
    Card ability(int n)const{
        auto& k=world::skill_data[n];
        int value=game::skill_level(who,n);
        Card c={Card::Skill,n,int(k.image),abilityName(n),reportValue(value,true),abilityHelp(n)};
        if(c.title.empty())c.title=tr("Навык ","Skill ")+num(n+1);
        c.base(tr("Базовое значение","Base value"),k.base);
        for(long id:{k.statA,k.statB})if(id>=0 && id<fo::STAT_real_max_stat)
            c.change(statName(id),k.statMulti*stat(who,id));
        int spent=game::skill_points(who,n)*k.skillPointMulti;
        c.change(tr("Получено за обучение","From training"),spent);
        if(isPlayer){
            if(game::skill_is_tagged(n)){
                c.tint=cream;
                c.change(tr("Основной навык","Tag skill"),spent+(ranks[51] && world::tag_skill[3]==n?0:20));
            }
            SourceFacts::traits(c,who,n,game::trait_adjust_skill(n),true);
            SourceFacts::perks(c,n,game::perk_adjust_skill(who,n),ranks.data());
            c.change(tr("Сложность игры","Game difficulty"),game::skill_game_difficulty(n));
        }
        c.finish(value);return c;
    }
    void talents(){
        for(int n:{int(world::pc_trait[0]),int(world::pc_trait[1])})if(isPlayer && n>=0 && n<fo::TRAIT_count){
            auto& data=world::trait_data[n];
            Str labelText=traitTitle(n);
            if(labelText.empty())continue;
            Card line={Card::Trait,n,int(data.image),labelText,tr("Черта","Trait"),traitHelp(n),cream};
            groups[Talents].push_back(line);
        }
        for(int n=0;n<fo::PERK_count;++n){
            ranks[n]=game::perk_level(who,n);
            if(ranks[n]<=0)continue;
            Str name=perkTitle(n);
            if(name.empty())continue;
            bool dependency=(n>=53 && n<=57)||n==70||n==71;
            Card line={Card::Perk,n,int(game::perk_skilldex_fid(n)),name,dependency?"":num(ranks[n]),perkHelp(n),dependency?red:green};
            auto& info=activePerk(n);
            if(info.stat>=0 && info.stat<fo::STAT_real_max_stat)
                line.change(statName(info.stat),info.statMod*ranks[n]);
            if(info.ranks>1)line.note(tr("Ступень","Stage"),statsPair(ranks[n],info.ranks));
            groups[dependency?Effects:Talents].push_back(line);
        }
        auto collect=[](void* object,bool trait,int rank,int icon,const char* name,const char* description){
            auto& list=static_cast<PlayerFile*>(object)->groups[Talents];
            list.push_back({trait?Card::Trait:Card::Perk,int(list.size())+fo::PERK_count,icon,label(name),trait?tr("Черта","Trait"):num(rank),label(description),cream});
        };
        sfall::RefitAwards(this,collect);
    }
    void explainTalents(){
        for(auto& talent:groups[Talents]){
            auto lookup=[&](const Card& source){
                for(auto& fact:source.facts)if(fact.text==talent.title){
                    for(auto& old:talent.facts)if(old.text==source.title && old.number==fact.number)return;
                    talent.note(source.title,fact.number,fact.tone);
                }
            };
            for(auto& entry:special)lookup(entry);
            for(auto& entry:groups[StatsList])lookup(entry);
            size_t before=talent.facts.size();
            for(auto& entry:groups[SkillsList])lookup(entry);
            if(talent.facts.size()==before+fo::SKILL_count){
                auto fact=talent.facts.back();
                bool match=true;
                for(size_t i=before;i<talent.facts.size();++i)if(fact.number!=talent.facts[i].number)match=false;
                if(match){talent.facts.resize(before);talent.note(tr("Все навыки","All skills"),fact.number,fact.tone);}
            }
        }
    }
    void effects(){
        auto add=[&](Str name,Str value,Str why,int image,Byte color)->Card&{
            auto& lines=groups[Effects];
            lines.push_back({Card::Effect,int(lines.size()),image,name,value,why,color});
            return lines.back();
        };
        if(who->critter.poison)add(tr("Отравление","Poison"),num(who->critter.poison),statHelp(36),world::stat_data[36].image,red);
        if(who->critter.rads)add(tr("Облучение","Radiation"),num(who->critter.rads),statHelp(37),world::stat_data[37].image,who->critter.rads>=100?red:brass);
        auto injury=injuries(who);
        if(!injury.empty())add(tr("Травмы","Injuries"),"",injury,world::skill_data[7].image,red);
        if(spare(who)<0)add(tr("Перегруз","Overloaded"),num(-spare(who)),tr("Избыточный вес уменьшает запас очков действия.","Excess weight reduces available Action Points."),world::stat_data[12].image,red);
        if(Obj* v=gear(who,0)){
            Card& source=add(nameOf(v),tr("Броня","Armor"),protoName(v->protoId,1),world::stat_data[9].image,soft);
            fo::Proto* p=nullptr;
            if(util::GetProto(v->protoId,&p) && p->item.type==armor){
                auto& a=p->item.armor;
                source.change(statName(9),a.armorClass);
                for(int n=0;n<7;++n){
                    source.change(statName(17+n),a.damageThreshold[n]);
                    source.change(statName(24+n),a.damageResistance[n]);
                }
                if(a.perk>=0 && a.perk<fo::PERK_count)source.note(perkTitle(a.perk),{},cream);
            }
        }
        int safe=0;
        std::map<int,int> drugs;
        for(auto* e=world::queue;e && safe++<65536;e=e->next){
            if(e->object!=who || !e->data)continue;
            if(e->type!=fo::drug_effect_event && e->type!=fo::addict_event)continue;
            bool withdrawal=e->type==fo::addict_event;
            auto drug=reinterpret_cast<fo::QueueDrugData*>(e->data);
            auto habit=reinterpret_cast<fo::QueueAddictData*>(e->data);
            int pid=withdrawal?habit->drugPid:drug->pid;
            if(pid<=0 || pid>=0x1000000)continue;
            int id=withdrawal?-pid:pid;
            Str name=protoName(pid);
            if(name.empty())continue;
            if(!drugs.count(id)){
                drugs[id]=int(groups[Effects].size());
                add(name,withdrawal?tr("Завис.","Addiction"):tr("Эффект","Effect"),protoName(pid,1),world::skill_data[6].image,withdrawal?red:brass);
            }
            auto& source=groups[Effects][drugs[id]];
            int minutes=(std::max(0,int(e->time-world::fallout_game_time))+599)/600;
            Clock t;t.read();auto due=t.after(minutes);
            Str when=(minutes>=1440 || t.day!=due.day?due.date()+" ":"")+due.time();
            source.note(withdrawal?(habit->wait?tr("Начало абстиненции","Withdrawal starts"):tr("Конец абстиненции","Withdrawal ends")):tr("Смена действия","Next effect"),when,brass);
            if(!withdrawal){
                int ids[]={int(drug->stat0),int(drug->stat1),int(drug->stat2)};
                int amounts[]={drug->amount0,drug->amount1,drug->amount2};
                for(int i=0;i<3;++i)if(ids[i]>=0 && ids[i]<fo::STAT_real_max_stat){
                    if(ids[0]==-2 && i==1)source.note(statName(ids[i]),tr("переменно","varies"),soft);
                    else source.change(statName(ids[i]),amounts[i]);
                }
            }
        }
    }
    void reputation(){
        struct Karma {int variable,picture,name,description;};
        struct Rank {int threshold,message;};
        struct Town {int variable,city;};
        auto& rep=groups[Fame];
        Card general={Card::Reputation,0,47,tr("Карма","Karma"),signedAmount(globalValue(0)),{},brass};
        auto grades=reinterpret_cast<const Rank*>(world::getInt(0x518544));
        int best=std::numeric_limits<int>::min();
        int count=world::getInt(0x518548);
        for(int i=0;grades && i<count && i<512;++i){
            auto& g=grades[i];
            if(g.threshold<=globalValue(0) && g.threshold>=best){
                general.explanation=editorLine(g.message);best=g.threshold;
            }
        }
        rep.push_back(general);
        auto vars=reinterpret_cast<const Karma*>(world::getInt(0x51853C));
        count=world::getInt(0x518540);
        for(int i=0;vars && i<count && i<2048;++i){
            auto& k=vars[i];
            if(k.variable<=0 || !globalValue(k.variable))continue;
            Str title=editorLine(k.name);
            if(!title.empty())rep.push_back({Card::Reputation,k.variable,k.picture,title,"",editorLine(k.description)});
        }
#ifndef REFIT_PREVIEW
        constexpr int townCount=19;
        auto towns=reinterpret_cast<const Town*>(0x51854C);
#else
        constexpr int townCount=3;
        const Town towns[]={{216,0},{217,1},{218,2}};
#endif
        for(int i=0;i<townCount;++i){
            auto& city=towns[i];
            if(!validGlobal(city.variable) || city.city<0 || !game::wmAreaIsKnown(city.city))continue;
            int v=globalValue(city.variable);
            int grade=v<-30?6:v<-15?5:v<0?4:v==0?3:v<15?2:v<30?1:0;
            const char* labels[]={tr("Кумир","Idolized"),tr("Уважают","Liked"),tr("Принимают","Accepted"),tr("Нейтрально","Neutral"),tr("Недолюбливают","Disliked"),tr("Ненавидят","Hated"),tr("Презирают","Vilified")};
            Str status=editorLine(2000+grade);
            if(status.empty() || usesCyrillic(status)==uiEnglish)status=labels[grade];
            rep.push_back({Card::Reputation,city.variable,grade==3?141:grade<3?137:153,areaName(city.city),status,
                           editorLine(2100+grade),grade==3?soft:grade<3?green:red});
        }
    }
    void load(){
        *this=PlayerFile{};
        who=player();if(!who)return;
        title=nameOf(who);
        isPlayer=!world::partyMemberList || !world::partyMemberCount || world::partyMemberList[0].object==who;
        points=game::stat_pc_get(0);level=game::stat_pc_get(1);xp=game::stat_pc_get(2);
        nextLevel=sfall::RefitXP(level,game::stat_pc_min_exp());
        talents();
        for(int i=0;i<7;++i)special[i]=attribute(i);
        for(int i=0;i<fo::SKILL_count;++i)groups[SkillsList].push_back(ability(i));
        for(int i=7;i<=32;++i)if(i!=10)groups[StatsList].push_back(attribute(i));
        explainTalents();effects();
        reputation();
        std::array<int,fo::KILL_TYPE_count> counts{};
        long long total=0;
        for(int i=0;i<fo::KILL_TYPE_count;++i){
            counts[i]=game::critter_kill_count(i);
            if(counts[i]>0)total+=counts[i];
        }
        for(int i=0;i<fo::KILL_TYPE_count;++i)if(counts[i]>0){
            Card counter={Card::Kill,i,46,killTitle(i),num(counts[i]),killHelp(i)};
            counter.note(tr("Всего за игру","Total kills"),std::to_string(total),soft);
            int percent=int((100LL*counts[i]+total/2)/total);
            counter.note(tr("Доля категории","Share of total"),percent?num(percent)+"%":"<1%");
            groups[Kills].push_back(std::move(counter));
        }
        std::stable_sort(groups[Kills].begin(),groups[Kills].end(),
            [&](auto& a,auto& b){return counts[a.id]>counts[b.id];});
    }
};
} // namespace refit
