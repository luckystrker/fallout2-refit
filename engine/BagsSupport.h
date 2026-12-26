// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace refit {
// A stock and an offer share one scroll mechanism. Always resolve the
// translated hit area, including when a console has moved on a small screen.
int thumbLength(int height,int visible,int count){
    return limit(height*visible/std::max(1,count),std::min(16,height),height);
}
// Do not round a stationary click to a different row when there are more
// rows than physical pixels in the track. A click outside the thumb jumps
// directly to that part of the list, and dragging then keeps the grab point.
int trackPosition(Rect track,int point,int first,int visible,int last,bool initial){
    if(last<=0)return 0;
    int h=thumbLength(track.h,visible,last+visible),travel=track.h-h;
    if(travel<=0)return first;
    if(initial){
        int offset=point-track.y-travel*first/last;
        bool inside=offset>=0 && offset<h;
        ui.grabFirst=inside?first:-1;
        ui.grabY=inside?offset:h/2;
    }
    if(ui.grabFirst>=0 && point==ui.downY)return std::min(last,ui.grabFirst);
    return int((int64_t(limit(point-track.y-ui.grabY,0,travel))*last+travel/2)/travel);
}
void stockRail(Rect track,int pane,int visible){
    auto& l=bag.list[pane];
    int count=int(l.rows.size());
    if(count<=visible)return;
    auto& c=canvas();
    int h=thumbLength(track.h,visible,count);
    int offset=(track.h-h)*l.start/(count-visible);
    Act a{Verb::ScrollTrack,visible,pane};
    Byte edge=(ui.pressed==a || ui.over==a)?green:olive;
    c.fill(track,ink);c.rim(track,black,89);
    int x=track.x+2,y=track.y+offset;
    c.fill({x,y,track.w-4,h},edge);
    for(int dy=-3;dy<=3;dy+=3)c.fill({x,y+h/2+dy,track.w-4,1},ink);
    ui.add(track,a,tr("Перетащите ползунок или прокрутите колёсиком","Drag the slider or use the wheel"));
}
void scrubStock(int point,bool initial=false){
    Act a=ui.pressed;
    if(a.v!=Verb::ScrollTrack || unsigned(a.pane)>=4)return;
    for(auto& target:ui.areas)if(target.action==a){
        auto& l=bag.list[a.pane];
        int visible=a.n,last=int(l.rows.size())-visible;
        if(last<=0)return;
        int before=l.start;
        l.start=trackPosition(target.box,point,before,visible,last,initial);
        l.select(l.cursor+l.start-before,visible);
        bag.focus=a.pane;bag.fresh();bag.edit=-1;
        ui.dirty=true;
        return;
    }
}
// Split long localized item names into two physical lines using the original
// bitmap font, even when there is no space inside the first word.
void stockName(Rect box,const Str& name,Byte color,bool centered=false){
    auto& c=canvas();
    if(box.h>=26 && widthOf(name)>box.w){
        TextSize fit(std::min(textPercent,110));
        auto lines=wrap(name,box.w);
        if(lines.size()>1){
            Str tail=lines[1];
            for(size_t i=2;i<lines.size();++i)tail+=" "+lines[i];
            int half=box.h/2;
            c.text({box.x,box.y,box.w,half},lines[0],color,int(centered),centered);
            c.text({box.x,box.y+half,box.w,box.h-half},tail,color,int(centered),centered);
            return;
        }
    }
    c.text(box,name,color,int(centered),centered);
}
} // namespace refit
