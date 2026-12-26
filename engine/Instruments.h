// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace refit {
Byte noticeColor(const Str& message){
    Str s=normalized(message);
    auto has=[&](const char* word){return s.find(word)!=Str::npos;};
    if(has("ОПЫТ") || has("УРОВЕНЬ") || has("EXPERIENCE") || has("LEVEL UP"))return amber;
    if(has("ВОССТАНОВ") || has("ВЫЛЕЧ") || has("ИСЦЕЛ") || has("HEAL") || has("CURED"))return green;
    if(has("УРОН") || has("ПОВРЕЖД") || has("УБИТ") || has("ПОПАДАНИ") || has("РАНЕН") ||
        has("HITPOINT") || has("DAMAGE") || has("KILLED"))return red;
    if(has("ЗАДАНИ") || has("НЕХВАТАЕТ") || has("ЗАПЕРТ") || has("LOCKED") || has("QUEST"))return sand;
    return soft;
}
// The game stores a line, not a message, in each slot. Join continuation rows
// before wrapping to the actual monitor width. Never mutate the game's ring.
struct MonitorFeed {
    int last=0;
    void ingest(const char* data,int stride,int next){
        if(!data || (stride!=80 && stride!=256) || unsigned(next)>=100)return;
        Str line;
        auto commit=[&](){if(!line.empty())logbook.add(line,noticeColor(line));line.clear();};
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
        c.glass(r);
        c.part(16,{0,39,19,45},{r.x,r.cy()-22,19,45},true);
        c.part(16,{192,39,19,45},{r.right()-19,r.cy()-22,19,45},true);
        Rect box{r.x+21,r.y+13,r.w-42,r.h-26};
        c.text({box.x,box.y,box.w-65,20},logbook.offset?"ИСТОРИЯ  /  "+num(logbook.offset):"СОБЫТИЯ",brass);
        p.add(r,{Verb::History},"Колесо мыши   /   Прокрутить журнал");
        p.keycap({box.right()-62,box.y,30,20},{Verb::Bottom},"v","Вернуться к событиям",false,logbook.offset>0);
        p.keycap({box.right()-30,box.y,30,20},expand,logbook.expanded?"-":"+",
            (logbook.expanded?"Свернуть журнал    ":"Раскрыть журнал    ")+keys.name(Expand));
        box.y+=25;box.h-=25;
        c.line(box.x,box.y-4,box.right()-1,box.y-4,olive,true);
        int step=std::max(13,fontHeight()+1),count=int(logbook.entries.size());
        int index=logbook.offset=limit(logbook.offset,0,std::max(0,count-1));
        int n=0,free=box.h/step;
        clipped=false;
        for(;index<count && free>0;++index){
            auto& entry=logbook.entries[index];
            auto rows=wrap(entry.text,box.w-10);
            int rowsToPrint=std::min(free,int(rows.size()));
            if(!rowsToPrint)continue;
            free-=rowsToPrint;
            clipped=rowsToPrint<int(rows.size());
            int y=box.y+step*free;
            c.decal(entry.tone==red?85:entry.tone==amber || entry.tone==sand?84:83,box.x,y+step/2-2);
            for(int j=0;j<rowsToPrint;++j){
                Str line=rows[j];
                if(j==rowsToPrint-1 && clipped && !logbook.expanded)line+="...";
                c.text({box.x+10,y+step*j,box.w-10,step},line,entry.tone);
            }
            ++n;
        }
        fit=n;full=count;
    }
};
Str injuries(Obj* who){
    static const char* labels[]={"Левая нога","Правая нога","Левая рука","Правая рука","Слепота"};
    Str r;
    if(who)for(int i=0;i<5;++i)if(who->critter.damageFlags&(4<<i))r+=(r.empty()?Str{}:", ")+labels[i];
    return r;
}
Str addictions(Obj* who){
    if(!who || !world::partyMemberCount || world::partyMemberList[0].object!=who)return {};
    static const int ids[]={21,22,23,24,25,26,295,296};
    static const char* names[]={"Ядер-кола","Баффаут","Ментаты","Психо","Антирадин","Алкоголь","Трагик","Джет"};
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
    c.metal(r);
    int row=hp*4<=maxHp?2:hp*2<=maxHp?1:0;
    c.text({x+9,y+5,29,21},"ОЗ",cream,0,true);
    c.slit({x+w-89,y+4,83,23});
    counter(c,x+w-82,y+7,hp,3,row);
    c.text({x+w-52,y+4,10,21},"/",brass,1);
    counter(c,x+w-39,y+7,maxHp,3);
    segments(c,{x+6,y+29,w-12,15},hp,maxHp);
    p.add({x,y,w,44},{Verb::Indicator,0},"Здоровье    "+statsPair(hp,maxHp));
    int poison=who->critter.poison,rads=who->critter.rads;
    const bool lit[]={poison>0,rads>=100,!habit.empty(),!injury.empty()};
    const Str info[]={"Отравление    "+num(poison),"Облучение    "+num(rads),
        habit.empty()?"Зависимостей нет":"Зависимость    "+habit,injury.empty()?"Травм нет":injury};
    const char* tags[]={"ЯД","РД","ЗВ","ТР"};
    for(int i=0;i<4;++i){
        int step=(w-10)/4,sx=x+5+i*step;
        Rect lamp{sx,y+47,step,25};
        c.text({sx,y+46,step,13},tags[i],lit[i]?amber:sand,1,true);
        c.rim({lamp.cx()-4,y+60,9,9},ink,ash);
        c.fill({lamp.cx()-3,y+61,7,7},black);
        if(lit[i])c.decal(i<2?84:85,lamp.cx()-2,y+62);
        p.add(lamp,{Verb::Indicator,i+1},info[i]);
    }
    c.text({x+8,y+73,w/2-4,17},"КБ  "+num(stat(who,9)),cream,0,true);
    c.text({x+w/2,y+73,w/2-7,17},"ИНИЦ.  "+num(stat(who,13)),sand,2,true);
    p.add({x+4,y+72,w-8,20},{Verb::Indicator,5},"Класс брони   /   Порядок хода");
    c.slit({x+5,y+94,w-10,23});
    c.text({x+11,y+96,26,18},"ОД",points?green:amber);
    c.text({x+34,y+96,w-45,18},statsPair(points,maxAP)+(bonus?" +"+num(bonus):""),
        cost>points?red:cost>0?amber:green,2);
    int lights=std::min(32,std::max(points,maxAP)+bonus);
    int perRow=lights>13?(lights+1)/2:lights;
    for(int i=0;i<lights;++i){
        int step=std::min(10,(w-14)/perRow);
        int px=r.cx()-step*perRow/2+step*(i%perRow),py=y+(lights>13?121:126)+10*(i/perRow);
        bool extra=i>=std::max(points,maxAP);
        c.fill({px-1,py-1,7,7},black);
        c.rim({px-2,py-2,9,9},ink,ash);
        if(extra){
            c.fill({px,py,5,5},i>=lights-moveOnly?amber:soft);
            c.rim({px-1,py-1,7,7},brass,cream);c.pixel(px+1,py+1,cream);
        }else if(i<points)c.decal(i>=points-cost?84:83,px,py);
    }
    p.add({x,y+93,w,r.h-93},{Verb::Indicator,6},"Очки действия   "+statsPair(points,maxAP)+
        (bonus?"    Только движение   "+num(bonus):"")+(cost>0?"    Расход   "+num(cost):""));
}
} // namespace refit
