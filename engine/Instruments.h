// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace refit {
bool saveReceipt(const Str& s){
    return s.find("СОХРАНЕНИЕИГРЫПРОШЛОУСПЕШНО")!=Str::npos ||
        s=="ИГРАСОХРАНЕНА." || s=="ИГРАСОХРАНЕНА" ||
        s=="GAMESAVED." || s=="GAMESAVED" || s=="QUICKGAMESAVED." ||
        s=="QUICKSAVESUCCESSFUL." || s=="GAMESAVESUCCESSFUL.";
}
Byte noticeColor(const Str& message){
    Str s=normalized(message);
    auto has=[&](const char* word){return s.find(word)!=Str::npos;};
    if(saveReceipt(s))return green;
    if(has("НЕПОЛУЧАЕТСЯ") || has("НЕУДАЛОСЬ") || has("НЕУДАЕТСЯ") ||
       has("YOUFAIL") || has("UNABLETOHEAL") || has("FAILED"))return sand;
    if(has("ОПЫТ") || has("УРОВЕНЬ") || has("EXPERIENCE") || has("LEVELUP") || has("NEWLEVEL"))return amber;
    if(has("ВОССТАНОВ") || has("ВЫЛЕЧ") || has("ИСЦЕЛ") || has("HEAL") || has("CURED"))return green;
    if(has("УРОН") || has("ПОВРЕЖД") || has("УБИТ") || has("ПОПАДАНИ") || (has("РАНЕН") && !has("ХРАНЕН")) ||
        has("HITPOINT") || has("DAMAGE") || has("KILLED"))return red;
    if(has("ЗАКЛИНИ") || has("ЗАЕЛО") || has("JAMMED"))return sand;
    if(has("ЗАДАНИ") || has("НЕХВАТАЕТ") || has("ЗАПЕРТ") || (has("LOCKED") && !has("UNLOCKED")) || has("QUEST") || has("NOTENOUGH"))return sand;
    return soft;
}
// The game stores a line, not a message, in each slot. Join continuation rows
// before wrapping to the actual monitor width. Never mutate the game's ring.
struct MonitorFeed {
    int last=0;
    void ingest(const char* data,int stride,int next){
        if(!data || (stride!=80 && stride!=256) || unsigned(next)>=100)return;
        Str line;
        auto commit=[&](){
            // sfall and the stock F6 handler may report the same save.
            // Keep one verified message with the correct save kind.
            if(!line.empty() && (session.notice.empty() || nowMs()-session.noticeAt>4000 ||
                                 !saveReceipt(normalized(line))))logbook.add(line,noticeColor(line));
            line.clear();
        };
        while(last!=next){
            auto* start=data+last*stride;
            auto end=std::find(start,start+stride,'\0');
            last=(last+1)%100;
            if(end==start || end==start+stride)continue;
            if(Byte(*start)==0x95){commit();++start;}
            while(start!=end && *start==' ')++start;
            while(start<end && Byte(end[-1])<=32)--end;
            if(start==end)continue;
            if(!line.empty())line+=" ";
            line.append(start,end);
        }
        commit();
    }
    void read(){
#ifndef REFIT_PREVIEW
        if(!world::getInt(FO_VAR_disp_init)){last=0;return;}
        auto* data=HRP::IFaceBar::display_string_buf;
        int stride=data==reinterpret_cast<char*>(FO_VAR_display_string_buf)?80:256;
        ingest(data,stride,world::getInt(FO_VAR_disp_start));
#endif
    }
};
MonitorFeed feed;
struct DisplayLog {
    int fit=0,full=0;
    bool clipped=false;
    void scroll(int dir){
        if(dir>0)logbook.offset=std::max(0,logbook.offset-dir);
        else logbook.offset=std::min(int(logbook.entries.size())-1,logbook.offset-dir);
        logbook.offset=std::max(logbook.offset,0);
        logbook.changed=true;
    }
    void draw(Panel& p,Rect r,Act expand={Verb::LogSize}){
        auto& c=p.surface.raster;
        bool compactLog=r.h<=100;
        Rect box{r.x+21,r.y+13,r.w-42,r.h-26};
        p.add(r,{Verb::History},tr("Колесо мыши   /   Прокрутить журнал","Mouse wheel   /   Scroll log"));
        if(compactLog){
            // Preserve the rounded monitor, its retaining screws and lip.
            c.panel(16,{0,0,212,99},r,28,27,false);
            box={r.x+23,r.y+24,r.w-46,r.h-36};
            c.dim({box.x,box.y,box.w,box.h});
            Rect tab{r.right()-61,r.y+2,33,19};
            if(!session.notice.empty() && nowMs()-session.noticeAt<3600){
                TextSize fixed(100);
                bool ok=session.noticeOk;
                Rect lamp{r.x+28,r.y+3,tab.x-r.x-(logbook.offset?65:31),18};
                c.slit(lamp);c.decal(ok?83:85,lamp.x+6,lamp.cy()-2);
                c.text({lamp.x+15,lamp.y,lamp.w-19,lamp.h},ok?tr("Сохранено","Saved"):tr("Ошибка","Error"),ok?green:red);
                p.add(lamp,{Verb::Indicator,7},session.notice);
            }
            p.keycap(tab,expand,logbook.expanded?"-":"+",(logbook.expanded?tr("Свернуть","Collapse"):tr("Раскрыть","Expand"))+keys.hint(Expand));
            if(logbook.offset)p.keycap({tab.x-34,tab.y,33,19},{Verb::Bottom},"v",tr("К последним событиям","Latest events"));
        }else{
            c.glass(r);
            c.part(16,{0,39,19,45},{r.x,r.cy()-22,19,45},true);
            c.part(16,{192,39,19,45},{r.right()-19,r.cy()-22,19,45},true);
            c.text({box.x,box.y,box.w-65,20},logbook.offset?tr("ИСТОРИЯ  /  ","HISTORY  /  ")+num(logbook.offset):tr("СОБЫТИЯ","MESSAGES"),brass);
            p.keycap({box.right()-62,box.y,30,20},{Verb::Bottom},"v",tr("Вернуться к событиям","Return to messages"),false,logbook.offset>0);
            p.keycap({box.right()-30,box.y,30,20},expand,logbook.expanded?"-":"+",
                (logbook.expanded?tr("Свернуть журнал","Collapse log"):tr("Раскрыть журнал","Expand log"))+keys.hint(Expand));
            box.y+=25;box.h-=25;
            c.line(box.x,box.y-4,box.right()-1,box.y-4,olive,true);
        }
        int step=std::max(13,fontHeight()+1),count=int(logbook.entries.size());
        int index=logbook.offset=limit(logbook.offset,0,std::max(0,count-1));
        int n=0,free=box.h/step;
        clipped=false;
        for(;index<count && free>0;++index){
            auto& entry=logbook.entries[index];
            int first=index;
            // Collapse adjacent repeats only at the live end of the little
            // monitor. Opening or scrolling always exposes the original log.
            if(compactLog && !logbook.offset && !logbook.expanded){
                while(index+1<count && logbook.entries[index+1].tone==entry.tone &&
                      logbook.entries[index+1].text==entry.text)++index;
            }
            Str repeats=first==index?Str{}:"x"+num(index-first+1)+"  ";
            auto rows=wrap(repeats+entry.text,box.w-10);
            int rowsToPrint=std::min(free,int(rows.size()));
            if(!rowsToPrint)continue;
            free-=rowsToPrint;
            clipped=rowsToPrint<int(rows.size());
            int y=box.y+step*free;
            c.decal(entry.tone==red?85:entry.tone==amber || entry.tone==sand?84:83,box.x,y+step/2-2);
            for(int j=0;j<rowsToPrint;++j){
                Str line=rows[j];
                if(j==rowsToPrint-1 && clipped)line=ellipsis(line+"...",box.w-10);
                c.text({box.x+10,y+step*j,box.w-10,step},line,entry.tone);
            }
            ++n;
        }
        fit=n;full=count;
    }
};
Str injuries(Obj* who){
    const char* labels[]={tr("Левая нога","Left leg"),tr("Правая нога","Right leg"),tr("Левая рука","Left hand"),tr("Правая рука","Right hand"),tr("Слепота","Blind")};
    Str r;
    if(who)for(int i=0;i<5;++i)if(who->critter.damageFlags&(4<<i))r+=(r.empty()?Str{}:", ")+labels[i];
    return r;
}
Str addictions(Obj* who){
    if(!who || !world::partyMemberCount || world::partyMemberList[0].object!=who)return {};
    static const int ids[]={21,22,23,24,25,26,295,296};
    const char* names[]={tr("Ядер-кола","Nuka-Cola"),tr("Баффаут","Buffout"),tr("Ментаты","Mentats"),tr("Психо","Psycho"),tr("Антирадин","RadAway"),tr("Алкоголь","Alcohol"),tr("Трагик","Tragic"),tr("Джет","Jet")};
    Str r;
    for(int i=0;i<8;++i)if(globalValue(ids[i])>0)r+=(r.empty()?Str{}:", ")+names[i];
    return r;
}
void segments(Canvas& c,Rect r,int value,int total,Byte color=0){
    c.slit(r);
    int count=std::max(1,(r.w-10)/6);
    int active=total>0?limit((count*value+total-1)/total,0,count):0;
    if(!color)color=value*4<=total?red:value*2<=total?amber:green;
    for(int i=0;i<count;++i){
        int x=r.x+5+i*(r.w-10)/count;
        c.fill({x,r.y+4,(r.w-10)/count-1,r.h-8},i<active?color:olive);
    }
}
void vitals(Panel& p,Rect r,int cost,int moveOnly=0){
    auto& c=p.surface.raster;
    auto* who=player();
    int hp=who->critter.health,maxHp=std::max(1,stat(who,7));
    int maxAP=std::max(1,stat(who,8)),points=inFight()?std::max(0,ap()):maxAP;
    int bonus=inFight()?limit(int(world::combat_free_move),0,99):0;
    auto injury=injuries(who),habit=addictions(who);
    int x=r.x,y=r.y,w=r.w;
    // Health and action points occupy the same positions in every turn.
    // Keep the four status lamps. Their labels appear on hover or on illness.
    int row=hp*4<=maxHp?2:hp*2<=maxHp?1:0;
    c.text({x+7,y+3,28,22},tr("ОЗ","HP"),cream,0,true);
    c.slit({x+w-92,y+3,84,22});
    counter(c,x+w-85,y+6,hp,3,row);
    c.text({x+w-56,y+3,13,21},"/",sand,1);
    counter(c,x+w-41,y+6,maxHp,3);
    segments(c,{x+5,y+26,w-11,13},hp,maxHp);
    int poison=who->critter.poison,rads=who->critter.rads;
    const bool lit[]={poison>0,rads>=100,!habit.empty(),!injury.empty()};
    const Str info[]={tr("Отравление    ","Poison    ")+num(poison),tr("Облучение    ","Radiation    ")+num(rads),
        habit.empty()?tr("Зависимостей нет","No addictions"):tr("Зависимость    ","Addiction    ")+habit,injury.empty()?tr("Травм нет","No injuries"):injury};
    const char* tags[]={tr("ЯД","PS"),tr("РД","RD"),tr("ЗВ","AD"),tr("ТР","IN")};
    Str health=nameOf(who)+tr("   /   Здоровье   ","   /   Health   ")+statsPair(hp,maxHp)+
        tr("    Класс брони   ","    Armor Class   ")+num(stat(who,9))+tr("    Инициатива   ","    Sequence   ")+num(stat(who,13));
    p.add({x,y,w,39},{Verb::Trigger,Character},health+tr("    Открыть карточку","    Open character sheet")+keys.hint(Character));
    for(int i=0;i<4;++i){
        int step=(w-10)/4,sx=x+5+i*step;
        Rect lamp{sx,y+39,step,16};
        int mx=lit[i]?sx+5:lamp.cx(),my=lamp.cy();
        c.rim({mx-4,my-4,9,9},ink,ash);
        c.fill({mx-3,my-3,7,7},black);
        c.pixel(mx-1,my-1,ash);
        if(lit[i]){
            c.decal(i<2?84:85,mx-2,my-2);
            c.text({sx+10,y+39,step-9,16},tags[i],i<2?amber:red,1,true);
        }
        p.add(lamp,{Verb::Indicator,i+1},info[i]);
    }
    if(!inFight()){
        Rect rest{x+4,y+57,w-9,r.h-60};
        c.slit(rest);
        c.text(rest.inner(2),nameOf(who),p.over==Act{Verb::Trigger,Character}?cream:soft,1);
        p.add(rest,{Verb::Trigger,Character},health+keys.hint(Character));
        return;
    }
    Rect charge{x+3,y+55,w-6,r.h-55};
    c.slit(charge);
    c.text({x+10,y+56,24,17},tr("ОД","AP"),green);
    c.text({x+34,y+56,w-45,17},statsPair(points,maxAP)+(bonus?" +"+num(bonus):""),
        cost>points?red:cost>0?amber:green,2);
    int lights=std::min(32,std::max(points,maxAP)+bonus);
    int step=std::min(10,(w-13)/lights);
    int left=r.cx()-step*lights/2,py=y+76;
    for(int i=0;i<lights;++i){
        int px=left+step*i;
        bool extra=i>=std::max(points,maxAP);
        if(step<7){
            c.fill({px,py,step-1,5},extra?(i>=lights-moveOnly?amber:69):i>=points?ash:i>=points-cost?amber:green);
            continue;
        }
        c.rim({px-1,py-1,7,7},black,ash);c.fill({px,py,5,5},ink);
        if(extra){
            c.fill({px,py,5,5},i>=lights-moveOnly?amber:69);
            c.rim({px-1,py-1,7,7},brass,cream);c.pixel(px+1,py+1,cream);
        }else if(i<points)c.decal(i>=points-cost?84:83,px,py);
    }
    p.add(charge,{Verb::Indicator,6},tr("Очки действия   ","Action Points   ")+statsPair(points,maxAP)+
        (bonus?tr("    Только движение   ","    Movement only   ")+num(bonus):"")+(cost>0?tr("    Расход   ","    Cost   ")+num(cost):""));
}
} // namespace refit
