// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace refit {
constexpr Captions<7> questFilters={{Phrase{"Все","All"},Phrase{"Активные","Active"},Phrase{"Выполнено","Completed"},Phrase{"Провалено","Failed"},Phrase{"Избранное","Favorites"},Phrase{"За неделю","Recent"},Phrase{"Здесь","Here"}}};
struct QuestLine {
    int entry=-1,place=-1,count=0;
};
struct Journal {
    Str query;
    int selected=-1,filter=1,start=0,page=1,scroll=0;
    bool editing=false;
    Rect left{},right{};
    std::vector<QuestLine> list;
    std::unordered_set<int> closed;
    Mission* selection(){
        return unsigned(selected)<quests.entries.size() && quests.entries[selected].state?&quests.entries[selected]:nullptr;
    }
    void collect() {
        int here=currentArea(),previous=-1,header=-1,first=-1;
        bool found=false;
        auto needle=normalized(query);
        list.clear();
        for(int i=0;i<int(quests.entries.size());++i) {
            auto& q=quests.entries[i];
            if(!q.matches(filter,needle,here))continue;
            if(q.place!=previous) {
                header=int(list.size());
                list.push_back({-1,q.place});
                previous=q.place;
            }
            ++list[header].count;
            if(closed.count(q.place) && needle.empty())continue;
            if(first<0)first=i;
            if(i==selected)found=true;
            list.push_back({i,q.place});
        }
        if(!found) {selected=first;scroll=0;}
        start=limit(start,0,int(list.size())-page);
        // Do not strand a single line above the next city heading.
        if(start>0 && start+1<int(list.size()) && list[start].entry>=0 && list[start+1].entry<0 && int(list.size())-start==page)++start;
    }
    void focus(int entry,bool mark=true) {
        selected=entry;scroll=0;
        if(auto* q=selection()) {
            if (mark)quests.markRead(*q);
        }
        for(int i=0;i<int(list.size());++i) if (list[i].entry==entry) {
            start=limit(start,i-page+1,i);
            break;
        }
    }
    void advance(int dir) {
        int n=int(list.size()),from=dir<0?n:-1;
        for(int i=0;i<n;++i)if(list[i].entry==selected){from=i;break;}
        for(int i=from+dir;i>=0 && i<n;i+=dir)
            if(list[i].entry>=0){focus(list[i].entry);return;}
    }
    void detail(Rect r) {
        auto& c=canvas();
        auto* q=selection();
        if(!q) {
            c.text({r.x,r.y+65,r.w,21},query.empty()?tr("Нет заданий","No quests"):tr("Ничего не найдено","No results"),soft,1);
            tubeKey({r.cx()-87,r.y+104,174,26},{Verb::Filter,0,1},tr("Показать все","Show all"));
            return;
        }
        c.text({r.x,r.y,r.w,23},upper(areaName(q->place)),green);
        c.text({r.x,r.y+24,r.w,18},states[q->state],q->state==3?69:soft);
        c.line(r.x,r.y+47,r.right()-1,r.y+47,88,true);
        int step=fontHeight()+4;
        int top=r.y+59,bottom=std::max(top+68,r.bottom()-175);
        int lines=std::max(1,(bottom-top)/step);
        auto title=q->title();int count=int(wrap(title,r.w-10).size());
        scroll=limit(scroll,0,count-lines);
        c.paragraph({r.x,top,r.w-10,lines*step},title,soft,scroll,step);
        rail({r.right()-4,top,3,lines*step},scroll,lines,count);
        ui.add({r.x,top-3,r.w,lines*step+6},{Verb::Scroll,0,1},tr("Прокрутить описание","Scroll description"));
        int y=bottom+8;
        c.text({r.x,y,r.w,21},tr("ХОД ЗАДАНИЯ","QUEST HISTORY"),green);
        c.line(r.x,y+24,r.right()-1,y+24,88,true);
        int history=pref('E',q->textId);
        if (!history)c.paragraph({r.x,y+34,r.w,60},tr("Записей об изменениях пока нет.","No changes recorded yet."),olive);
        for(int i=0;i<4;++i) {
            int event=(history>>(i*3))&7;
            if (!event || event>4)break;
            auto t=Clock::unpack(pref(char('a'+i),q->textId));
            Str prefix=dayAndMonth(t.day,t.month)+" "+t.time();
            c.text({r.x,y+31+i*20,r.w,20},prefix+"    "+events[event],i?olive:soft);
        }
        int w=r.w>289?141:(r.w-4)/2;
        tubeKey({r.x,r.bottom()-27,w,26},{Verb::Pin},q->favorite()?tr("В избранном","Favorite"):tr("Избранное","Favorites"),q->favorite(),tr("Сменить отметку   [F]","Toggle favorite   [F]"));
        tubeKey({r.x+w+4,r.bottom()-27,r.w-w-4,26},{Verb::Show},q->unread()?tr("Прочитал","Mark read"):tr("Прочтено","Read"),false,tr("Убрать отметку нового задания","Clear the new quest marker"),q->unread());
    }
    void draw(Rect r) {
        auto& c=canvas();
        int split=r.w*55/100;
        bool splitFilters=r.w<590 && textPercent>110;
        int sy=r.y+42+(splitFilters?29:0);
        int lineH=std::max(32,2*(fontHeight()+2)+4);
        left={r.x,sy+35,split-14,r.bottom()-(sy+35)};
        right={r.x+split+11,sy+35,r.w-split-11,left.h};
        page=std::max(1,(left.h-37)/lineH);
        collect();
        tubeSearch({r.x,r.y,r.w*62/100,27},0,query,editing,splitFilters?tr("Поиск","Search"):tr("Найти задание","Find a quest"));
        int count=0;for(auto& l:list) if(l.entry==-1)count+=l.count;
        c.text({r.x+r.w*62/100+7,r.y,r.w-r.w*62/100-7,27},tr("ЗАДАНИЯ  ","QUESTS  ")+num(count),green,2);
        int widths[]={8,15,16,16,16,17,12};
        int x=r.x;
        for(int i=0;i<7;i++) {
            int w=i==6?r.right()-x:r.w*widths[i]/100;
            int y=sy-7;
            if(splitFilters){
                if(i==4)x=r.x;
                if(i<4)y-=29;
                w=i==3||i==6?r.right()-x:r.w/(i<4?4:3);
            }
            tubeKey({x,y,w-3,26},{Verb::Filter,i},questFilters[i],i==filter,
                i==6?tr("Текущая локация","Current area"):i==5?tr("Обновлены за 7 игровых дней","Updated in the past 7 game days"):questFilters[i]);
            x+=w;
        }
        c.line(r.x+split-2,sy+34,r.x+split-2,r.bottom(),88);
        ui.add(left,{Verb::Scroll});
        int y=left.y;
        for (int j=0;j<page && start+j<int(list.size());++j,y+=lineH) {
            const auto& l=list[start+j];
            Rect box{left.x,y,left.w-8,lineH-2};
            if(l.entry==-1) {
                Act act{Verb::Group,l.place};
                bool collapsed=closed.count(l.place) && query.empty();
                c.fill(box,ui.over==act?92:94);
                c.text({box.x+5,y,box.w-12,box.h},Str(collapsed?"[+]  ":"[-]  ")+upper(areaName(l.place))+"   "+num(l.count),green);
                ui.add(box,act,query.empty()?tr("Свернуть или развернуть город","Expand or collapse town"):tr("Очистите поиск, чтобы свернуть город","Clear the search to collapse a town"),query.empty());
                continue;
            }
            auto& q=quests.entries[l.entry];
            Act a{Verb::Select,l.entry};
            bool focus=l.entry==selected;
            currentRow(box,focus,ui.over==a);
            Str symbol=q.unread()?"!":q.favorite()?"*":q.state==2?"+":q.state==3?"X":"-";
            c.text({box.x+4,y,18,box.h},symbol,q.unread() || q.favorite()?69:olive,1);
            int step=fontHeight()+2;
            int width=box.w-27;
            auto lines=wrap(q.title(),width);
            Byte tone=focus?green:q.state==1?soft:72;
            if (lines.size()>1) {
                c.text({box.x+23,y+2,width,step},lines[0],tone);
                c.text({box.x+23,y+step+2,width,step},lines.size()>2?ellipsis(lines[1]+"...",width):lines[1],tone);
            } else c.text({box.x+23,y,width,box.h},q.title(),tone);
            ui.add(box,a,q.title());
        }
        rail({left.right()-4,left.y,3,page*lineH},start,page,int(list.size()));
        pageDirections({left.x,left.bottom()-27,left.w-8,26},start,page,int(list.size()));
        detail(right);
    }
    void toggleFav() {
        if(auto* q=selection())flip('Q',q->textId);
    }
    void click(Act a,Event e) {
        if(filterClick(a,query,editing)){start=0;return;}
        switch(a.v) {
        case Verb::Filter: filter=a.n;if(a.pane){query.clear();closed.clear();}start=0;break;
        case Verb::Select:focus(a.n);if (e.code==1)toggleFav();break;
        case Verb::Group:if(!closed.erase(a.n))closed.insert(a.n);break;
        case Verb::Prev:case Verb::Next:start+=a.v==Verb::Next?page:-page;break;
        case Verb::Pin:toggleFav();break;
        case Verb::Show:focus(selected);break;
        default:break;
        }
    }
    bool key(Event e) {
        Str before=query;
        if (filterKey(e,query,editing)) {if(query!=before)start=0;return true;}
        if(e.code==DIK_UP || e.code==DIK_DOWN)advance(e.code==DIK_DOWN?1:-1);
        else if(e.code==DIK_F)toggleFav();
        else if (e.code==DIK_NEXT || e.code==DIK_PRIOR)start+=e.code==DIK_NEXT?page:-page;
        else if(e.code==DIK_RETURN)focus(selected);
        else if(e.code>=DIK_1 && e.code<=DIK_7){filter=e.code-DIK_1;start=0;}
        else return false;
        return true;
    }
    void wheel(int n) {
        if(right.inside(ui.mx,ui.my))scroll+=n;
        else start+=n;
    }
};
} // namespace refit
