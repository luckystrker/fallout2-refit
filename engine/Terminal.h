// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace refit {
// Common green-tube controls. The focus mark, border and brighter type make
// selection readable independently of colour and of the mouse cursor.
void rail(Rect r,int first,int rows,int total) {
    if (total<=rows || r.h<10 || !total)return;
    auto& c=canvas();
    c.fill(r,93);
    int thumb=limit(rows*r.h/total,7,r.h);
    int pos=limit(first,0,total-rows)*(r.h-thumb)/(total-rows);
    c.fill({r.x,r.y+pos,r.w,thumb},72);
    c.fill({r.x,r.y+pos,r.w,1},green);
}
void currentRow(Rect r,bool selected,bool hover) {
    auto& c=canvas();
    if (!selected && !hover)return;
    c.fill(r,selected?94:95);
    c.rim(r,selected?218:88,selected?219:88);
    if (selected)c.fill({r.x,r.y,3,r.h},green);
}
void tubeKey(Rect r,Act action,const Str& text,bool selected=false,Str hint="",bool enabled=true) {
    auto& c=canvas();
    bool over=enabled && ui.over==action;
    currentRow(r,selected,over);
    if(!selected && !over)c.rim(r,91,93);
    c.text(r.inner(2),text,!enabled?88:selected?green:over?69:soft,1);
    ui.add(r,action,hint.empty()?text:hint,enabled);
}
void tubeSearch(Rect r,int pane,const Str& text,bool focus,const Str& empty=tr("Поиск","Search")) {
    auto& c=canvas();
    Rect box{r.x,r.y,r.w-87,r.h};
    c.fill(box,100);c.rim(box,focus?217:90,93);
    c.text({box.x+9,box.y,box.w-18,box.h},text.empty()&&!focus?empty+"  [Ctrl+F]":text+(focus?"_":""),focus?green:(text.empty()?olive:soft));
    ui.add(box,{Verb::Find,0,pane},tr("Начать поиск   [Ctrl+F]","Start search   [Ctrl+F]"));
    tubeKey({box.right()+4,r.y,45,r.h},{Verb::Language,0,pane},ui.english?"EN":tr("РУ","RU"),false,tr("Tab меняет раскладку","Tab switches the keyboard layout"));
    tubeKey({r.right()-34,r.y,34,r.h},{Verb::Clear,0,pane},"X",false,tr("Очистить поиск","Clear search"));
}
bool filterKey(Event e,Str& query,bool& typing) {
    int k=e.code;
    if (e.ctrl && k==DIK_F) {typing=true;return true;}
    if(!typing) return false;
    if (k==DIK_TAB) ui.english=!ui.english;
    else if(k==DIK_RETURN || k==DIK_ESCAPE)typing=false;
    else if(k==DIK_BACK && e.ctrl)query.clear();
    else textKey(query,k,ui.english);
    return true;
}
bool filterClick(Act a,Str& query,bool& typing) {
    if (a.v==Verb::Find || a.v==Verb::Language) {
        if (a.v==Verb::Language)ui.english=!ui.english;
        typing=true;return true;
    }
    typing=false;
    if (a.v==Verb::Clear) {query.clear();return true;}
    return false;
}
void pageDirections(Rect r,int first,int count,int total,int pane=0) {
    auto& c=canvas();
    tubeKey({r.x,r.y,35,r.h},{Verb::Prev,0,pane},"<",false,tr("Предыдущая страница","Previous page"),first>0);
    c.text({r.x+39,r.y,r.w-78,r.h},total?num(first+1)+"-"+num(std::min(first+count,total))+" / "+num(total):"0 / 0",olive,1);
    tubeKey({r.right()-35,r.y,35,r.h},{Verb::Next,0,pane},">",false,tr("Следующая страница","Next page"),first+count<total);
}
void terminalFrame(Canvas& c,Rect r) {
    c.panel(127,{220,0,420,480},r,34,33,false);
    if (!r.x) {
        c.part(127,{220,44,27,195},{r.x,r.y+42,27,r.h-58});
        for(int y:{r.y+44,r.bottom()-62})c.screw(r.x+4,y);
    }
    static auto lut=[] {
        std::array<Byte,256> t{};
        for(int i=0;i<256;++i)t[i]=Byte(i);
        t[12]=94;t[13]=95;t[14]=99;t[15]=100;t[202]=100;t[208]=95;
        return t;
    }();
    c.tint({r.x+27,r.y+33,r.w-48,r.h-53},lut);
}
} // namespace refit
