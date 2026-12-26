// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace scene {
using namespace refit;
void redrawPanel(){
    Font font;ui.areas.clear();canvas()=ui.background;current->draw();
}
void dragTrack(int pane,bool bottom){
    auto it=std::find_if(ui.areas.begin(),ui.areas.end(),[&](auto& h){
        return h.action.v==Verb::Rail && h.action.pane==pane;
    });
    check(it!=ui.areas.end(),"Drag target exists");
    auto hit=*it;
    auto r=hit.box;
    int grip=thumbLength(r.h,hit.action.n,hit.last+hit.action.n);
    int y=r.y+hit.first*(r.h-grip)/hit.last+grip/2;
    auto point=[&](int x,int y){
        auto& box=ui.surface.rect;
        preview::mx=box.x+(x*box.w+canvas().w/2)/canvas().w;
        preview::my=box.y+(y*box.h+canvas().h/2)/canvas().h;
    };
    point(r.x+1,y);
    process({1,0});
    check(ui.pressed==hit.action,"Grab from outside the narrow visible strip");
    // A grabbed track keeps the original column even when the pointer leaves it.
    point(r.cx()-100,bottom?r.bottom()+20:r.y-20);
    process({2,0});
    check(ui.pressed.v==Verb::None && !ui.dragging,"No sticky drag");
    redrawPanel();
    auto now=ui.hit(r.cx(),r.cy());
    check(now.action==hit.action && now.first==(bottom?hit.last:0),"Track reaches both ends");
}
void journalChecks(){
    auto saved=quests;
    auto globals=preview::prefs;auto failures=preview::failures;
    auto oldLog=logbook;
    preview::prefs.clear();preview::failures.clear();
    quests=Quests{};quests.load();
    check(!quests.entries.empty(),"RP journal fixture");
    std::unordered_set<int> ids;
    for(auto& q:quests.entries){
        check(ids.insert(q.textId).second,"Unique quest ID");
        check(q.classify(q.show-1)==0 && q.classify(q.show)==1 && q.classify(q.done)==2,
            "Mission thresholds "+num(q.textId));
        preview::failures[q.gvar]=q.done;
        check(q.classify(q.done)==3 && q.classify(q.show-1)==0,"Failure respects discovery");
        preview::failures.clear();
        q.state=0;
        check(q.title().empty() && !q.matches(0,"",q.place),"No spoilers before discovery");
        q.state=1;
        check(!q.title().empty() && q.matches(1,normalized(q.title()),q.place),"Exposed quest searchable "+num(q.textId));
    }
    auto all=quests.entries;
    // Last page begins with the final quest of the preceding town.
    quests.entries={all[0],all[1],all[2]};
    quests.entries[0].place=quests.entries[1].place=0;quests.entries[2].place=1;
    Journal edge;edge.page=3;edge.start=2;edge.selected=1;edge.collect();
    check(edge.start==2 && edge.selectedRow()==edge.start && edge.list.size()==5,"No row lost before city header");
    edge.advance(1);check(edge.selected==2,"Move across city header");
    edge.advance(-1);check(edge.selected==1,"Return across city header");
    int checked=0;
    for(bool en:{false,true}){
        setLocale(en?English:Russian);preview::englishPass=en;
        for(int width:{800,1280}){
            beginView(Screen::Journal,width,width==800?600:720);
            auto& j=pipView.journal;
            quests.entries=all;
            for(auto& q:quests.entries)setPref('U',q.textId,1);
            quests.unread=int(all.size());
            redrawPanel();
            int total=int(j.list.size()),last=total-j.page;
            check(total>j.page && j.page>2 && j.selected==0,"Open a long active journal");
            dragTrack(0,true);
            check(j.start==last && quests.unread==int(all.size()),"Dragging never marks missions read");
            dragTrack(0,false);
            std::vector<bool> found(all.size(),false);
            for(int pos=0;pos<=last;++pos){
                j.start=pos;j.collect();
                check(j.start==pos,"Stable first row "+num(pos));
                for(int i=pos;i<pos+j.page;++i)if(j.list[i].entry>=0)found[j.list[i].entry]=true;
            }
            check(std::all_of(found.begin(),found.end(),[](bool b){return b;}),"Every visible mission reachable");
            press(DIK_HOME);redrawPanel();
            for(int n=0;n<int(all.size());++n){
                check(j.selected==n && j.selectedRow()>=j.start && j.selectedRow()<j.start+j.page,
                    "Keyboard reaches mission "+num(n));
                check(!j.selection()->unread() && quests.unread==int(all.size())-n-1,"Only selected rows acknowledged");
                ++checked;
                if(n+1<int(all.size()))press(DIK_DOWN);
            }
            press(DIK_HOME);press(DIK_NEXT);
            check(j.start>0 && j.selectedRow()>=j.start && j.selectedRow()<j.start+j.page,"PageDown keeps cursor visible");
            press(DIK_END);redrawPanel();
            check(j.start==last && j.selected==int(all.size())-1,"End reaches last mission");
            auto lastId=j.selected;
            press(DIK_F);press(DIK_5);redrawPanel();
            check(j.selection() && j.selected==lastId && j.list.size()==2 && j.start==0,"Find just the pinned mission");
            press(DIK_1);redrawPanel();
            check(j.selected==lastId && j.selectedRow()>=j.start && j.selectedRow()<j.start+j.page,
                  "Reveal selection when clearing filters");
            press(DIK_F);
            press(DIK_HOME);redrawPanel();
            int place=j.selection()->place;
            choose({Verb::Group,place});redrawPanel();
            check(!j.selection() || j.selection()->place!=place,"Collapse hides current row");
            j.query=all[0].title();j.refilter();redrawPanel();
            check(j.selection() && j.selection()->place==place,"Search inside a folded town");
            choose({Verb::Clear});redrawPanel();
            check(j.closed.count(place)>0 && (!j.selection() || j.selection()->place!=place),"Search preserves folding");
            j.closed.clear();j.refilter();press(DIK_HOME);
            auto& words=preview::messages[{12,all[0].textId}];
            auto source=words;
            for(int i=0;i<70;++i)words+=" "+source;
            redrawPanel();
            dragTrack(1,true);
            check(j.start==0 && j.scroll>0 && j.selected==0,"Independent description scrollbar");
            press(DIK_HOME,false,true);redrawPanel();
            check(j.scroll==0,"Keyboard scrolls description");
            press(DIK_NEXT,false,true);redrawPanel();
            check(j.scroll>0 && j.start==0 && j.selected==0,"Description page does not change active quest");
            words=source;
        }
    }
    std::cout<<"Journal checks   "<<ids.size()<<" records, "<<checked<<" keyboard selections\n";
    quests=saved;preview::prefs=globals;preview::failures=failures;logbook=oldLog;
    setLocale(settings[UiLanguage]);preview::englishPass=false;
    current=nullptr;ui=Panel{};
}
} // namespace scene
