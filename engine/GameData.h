// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace refit {
// Resolve data through Fallout so loose files, language and active DAT order
// are respected. The test build supplies the same tables from a private copy.
Str msg(int file,int id) {
    if (id<0 || file<0 || file>20) return {};
#ifdef REFIT_PREVIEW
    return preview::messages[{file,id}];
#else
    auto* list=sfall::Message::gameMsgFiles[file];
    return list && list->nodes && list->numMsgs>0?label(util::MessageSearch(list,id)):Str();
#endif
}
template<class F> bool gameLines(const char* path,F accept) {
#ifdef REFIT_PREVIEW
    std::ifstream input(preview::path+"\\data\\"+path);
    if (!input && std::strcmp(path,"data\\holodisk.txt")==0 && preview::files.count(-11)){
        auto& bytes=preview::files.at(-11);
        std::istringstream fromDat(Str(bytes.begin(),bytes.end()));
        Str line;while(std::getline(fromDat,line))accept(line.c_str());
        return true;
    }
    if (!input) return false;
    Str line;while(std::getline(input,line)) accept(line.c_str());
#else
    auto* file=game::db_fopen(path,"rt");
    if (!file)return false;
    char buf[2048];
    while(game::db_fgets(buf,sizeof buf,file))accept(buf);
    game::db_fclose(file);
#endif
    return true;
}
bool validGlobal(int n) {return world::game_global_vars && unsigned(n)<world::num_game_global_vars;}
int globalValue(int n) {return validGlobal(n)?world::game_global_vars[n]:0;}
int currentArea() {
    long area=-1;
    if ((sfall::GetLoopFlags()&sfall::WORLDMAP) || game::wmMatchAreaFromMap(world::map_number,&area)!=0)
        return int(world::WorldMapCurrArea);
    return area;
}
Str areaName(int n) {
    Str name=n>=0?msg(8,1500+n):"";
    return name.empty()?tr("Пустошь","Wasteland"):name;
}
Str digits(int v,int n=2) {
    auto s=num(v);
    return Str(std::max(0,n-int(s.size())),'0')+s;
}
const char* monthName(int month){
    static constexpr Captions<12> names={{Phrase{"ЯНВ","Jan"},Phrase{"ФЕВ","Feb"},Phrase{"МАР","Mar"},
        Phrase{"АПР","Apr"},Phrase{"МАЙ","May"},Phrase{"ИЮН","Jun"},Phrase{"ИЮЛ","Jul"},Phrase{"АВГ","Aug"},
        Phrase{"СЕН","Sep"},Phrase{"ОКТ","Oct"},Phrase{"НОЯ","Nov"},Phrase{"ДЕК","Dec"}}};
    return names[limit(month,1,12)-1];
}
Str dayAndMonth(int d,int m){
    if(uiEnglish)return Str(monthName(m))+" "+digits(d);
    return digits(d)+"."+digits(m);
}
Str formatDate(int d,int m,int y){
    return dayAndMonth(d,m)+tr("."," ")+num(y);
}
struct Clock {
    long month=1,day=1,year=2241;
    int minutes=0;
    void read() {
        game::game_time_date(&month,&day,&year);
        int raw=game::game_time_hour();
        minutes=(raw/100)*60+raw%100;
    }
    Str date() const {return formatDate(day,month,year);}
    Str time() const {return digits(minutes/60)+":"+digits(minutes%60);}
    int pack() const {
        return int((unsigned(year)&4095u)<<20)|(int(month&15)<<16)|(int(day&31)<<11)|(minutes&2047);
    }
    static Clock unpack(int code) {
        Clock c;c.year=(unsigned(code)>>20)&4095;c.month=(code>>16)&15;
        c.day=(code>>11)&31;c.minutes=code&2047;return c;
    }
    Clock after(int delta) const {
        Clock out=*this;
        out.minutes+=std::max(0,delta);
        static const int days[]={31,28,31,30,31,30,31,31,30,31,30,31};
        out.day+=out.minutes/1440;out.minutes%=1440;
        out.month=limit(out.month,1,12);
        while(out.day>days[out.month-1]) {
            out.day-=days[out.month-1];
            if (++out.month>12) {out.month=1;++out.year;}
        }
        return out;
    }
};
void counter(Canvas& c,int x,int y,int value,int length,int row=0) {
    for(int i=length-1;i>=0;--i) {
        c.part(82,{9*(std::max(0,value)%10)+120*row,0,9,17},{x+9*i,y,9,17});
        value/=10;
    }
    if(row==2){
        // Preserve the engraved digit shapes and shadow. Saturated dark red
        // nearly disappears in a recessed counter at low health.
        static const auto bright=[]{
            std::array<Byte,256> lut{};
            for(int i=0;i<256;++i)lut[i]=Byte(i);
            const Byte light[]={126,127,129,130,131,132,134,136};
            for(int i=0;i<8;++i)lut[133+i]=light[i];
            lut[177]=132;lut[178]=134;lut[179]=135;lut[180]=137;
            lut[192]=130;lut[193]=133;lut[194]=135;lut[195]=138;
            return lut;
        }();
        c.tint({x,y,9*length,17},bright);
    }
}
struct LogLine {Str text;Byte tone;};
struct EventLog {
    std::deque<LogLine> entries;
    int offset=0;
    bool expanded=false,changed=false;
    void add(Str text,Byte tone=soft) {
        if(text.empty())return;
        if(offset>0)++offset;
        entries.push_front({std::move(text),tone});
        if(entries.size()>250)entries.pop_back();
        changed=true;
    }
};
EventLog logbook;
void report(const Str& message,Byte color=sand) {
    logbook.add(message,color);
    if(ui.kind!=Screen::None)ui.message(message);
}
struct Mission {
    int place=0,textId=0,gvar=0,show=0,done=0;
    int value=0,state=0;
    int classify(int v) const {
        if(!validGlobal(gvar) || v<show)return 0;
        if(sfall::RefitQuestFailed(gvar,v))return 3;
        return v>=done?2:1;
    }
    bool favorite()const{return pref('Q',textId)!=0;}
    bool unread()const{return pref('U',textId)!=0;}
    bool recent()const {
        auto ticks=DWORD(pref('T',textId));
        return ticks!=0 && world::fallout_game_time-ticks<=7*864000u;
    }
    Str title()const{return state?msg(12,textId):"";}
    bool matches(int filter,const Str& query,int here)const {
        if (!state)return false;
        if (filter>=1 && filter<=3 && state!=filter)return false;
        if (filter==4 && !favorite())return false;
        if (filter==5 && !recent())return false;
        if (filter==6 && place!=here)return false;
        return query.empty() || searchKey(areaName(place)+" "+title()).find(query)!=Str::npos;
    }
};
constexpr Captions<4> states={{"",Phrase{"Активно","Active"},Phrase{"Выполнено","Completed"},Phrase{"Провалено","Failed"}}};
constexpr Captions<5> events={{"",Phrase{"Получено","Received"},Phrase{"Выполнено","Completed"},Phrase{"Провалено","Failed"},Phrase{"Обновлено","Updated"}}};
struct Quests {
    std::vector<Mission> entries;
    bool initialized=false;
    DWORD lastScan=0;
    int unread=0;
    void load() {
        if(!world::game_global_vars || !world::num_game_global_vars) return;
        entries.clear();unread=0;
        gameLines("data\\quests.txt",[this](const char* line){
            Mission q;
            if (sscanf_s(line," %d , %d , %d , %d , %d",&q.place,&q.textId,&q.gvar,&q.show,&q.done)!=5) return;
            if (q.place<1500 || q.textId<=0 || !validGlobal(q.gvar)) return;
            q.place-=1500;
            q.value=globalValue(q.gvar);q.state=q.classify(q.value);
            if (q.state && q.unread())++unread;
            entries.push_back(q);
        });
        std::stable_sort(entries.begin(),entries.end(),[](const Mission& a,const Mission& b){return a.place<b.place;});
        initialized=true;lastScan=nowMs();
    }
    void record(Mission& q,int event) {
        Clock t;t.read();
        int id=q.textId;
        int history=pref('E',id);
        for(int i=3;i>0;--i)setPref(char('a'+i),id,pref(char('a'+i-1),id));
        setPref('a',id,t.pack());
        setPref('E',id,((history<<3)|event)&4095);
        setPref('T',id,world::fallout_game_time);
        if(!q.unread()) {setPref('U',id,1);++unread;}
        logbook.add(Str(events[event])+"  "+q.title(),event==3?red:green);
        ui.dirty=true;
    }
    void markRead(Mission& q) {
        if (!q.unread())return;
        setPref('U',q.textId,0);
        unread=std::max(0,unread-1);
    }
    void scan(bool immediate=false) {
        if(!initialized) {load();return;}
        if(!immediate && nowMs()-lastScan<180)return;
        lastScan=nowMs();
        for(auto& q:entries) {
            if(!validGlobal(q.gvar))continue;
            int value=globalValue(q.gvar);
            int old=q.state, next=q.classify(value);
            if(q.value==value && old==next)continue;
            q.value=value;q.state=next;
            if (!next) {markRead(q);continue;}
            if(next!=old || next==1) record(q,next==1 && old==1?4:next);
        }
    }
    int count(int place)const {
        return int(std::count_if(entries.begin(),entries.end(),[&](const Mission& q){return q.place==place && q.state==1;}));
    }
};
Quests quests;
} // namespace refit
