// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace refit {
// Common green-tube controls. The focus mark, border and brighter type make
// selection readable independently of colour and of the mouse cursor.
void rail(Rect r,int first,int rows,int total,int pane=0) {
    if(total<=rows || r.h<=16 || rows<1)return;
    auto& c=canvas();
    Act a{Verb::Rail,rows,pane};
    int thumb=thumbLength(r.h,rows,total),last=total-rows;
    first=limit(first,0,last);
    int pos=first*(r.h-thumb)/last;
    bool lit=ui.over==a || ui.pressed==a;
    c.fill(r,93);
    c.fill({r.x-1,r.y+pos,r.w+2,thumb},lit?soft:72);
    c.fill({r.x-1,r.y+pos,r.w+2,1},green);
    c.fill({r.x-1,r.y+pos+thumb-1,r.w+2,1},olive);
    // Keep the phosphor strip fine but give it a wider, independent hit area.
    ui.add({r.x-4,r.y,r.w+7,r.h},a,tr("Перетащить ползунок","Drag to scroll"));
    auto& target=ui.areas.back();
    target.first=first;target.last=last;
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
    if(hint.empty() || hint==text)hint=widthOf(text)>r.w-4?text:Str{};
    ui.add(r,action,hint,enabled);
}
// A short title sits on the same baseline as its marker. Longer titles
// keep both lines and expose the original on hover only when truncated.
void tubeTitle(Rect row,Act action,int left,const Str& text,Byte color){
    Rect field{row.x+left,row.y+1,row.w-left-5,row.h-2};
    int step=fontHeight();
    auto lines=wrap(text,field.w);
    int visible=std::max(1,field.h/step);
    if(lines.size()<=1)canvas().text(field,text,color);
    else{
        int count=std::min(visible,int(lines.size()));
        int y=field.cy()-count*step/2;
        for(int i=0;i<count;++i){
            Str label=lines[i];
            if(i+1==count && count<int(lines.size()))label=ellipsis(label+"...",field.w);
            canvas().text({field.x,y+i*step,field.w,step},label,color);
        }
    }
    ui.add(row,action,int(lines.size())>visible?text:Str{});
}
void tubeSearch(Rect r,int pane,const Str& text,bool focus,const Str& empty=tr("Поиск","Search")) {
    auto& c=canvas();
    Rect box{r.x,r.y,r.w-87,r.h};
    c.fill(box,100);c.rim(box,focus?217:90,93);
    ui.editor.draw(c,{box.x+9,box.y,box.w-18,box.h},text.empty()&&!focus?empty+"  [Ctrl+F]":text,focus,pane,focus?green:text.empty()?olive:soft);
    ui.add(box,{Verb::Find,0,pane},tr("Начать поиск   [Ctrl+F]","Start search   [Ctrl+F]"));
    tubeKey({box.right()+4,r.y,45,r.h},{Verb::Language,0,pane},ui.english?"EN":tr("РУ","RU"),false,tr("Tab меняет раскладку","Tab switches the keyboard layout"));
    tubeKey({r.right()-34,r.y,34,r.h},{Verb::Clear,0,pane},"X",false,tr("Очистить поиск","Clear search"));
}
bool filterKey(Event e,Str& query,bool& typing) {
    int k=e.code;
    if (e.ctrl && k==DIK_F) {ui.editor.focus(query,true);typing=true;return true;}
    if(!typing) return false;
    if (k==DIK_TAB) ui.english=!ui.english;
    else if(k==DIK_RETURN || k==DIK_ESCAPE)typing=false;
    else ui.editor.key(query,e,ui.english);
    return true;
}
bool filterClick(Act a,Str& query,bool& typing) {
    if (a.v==Verb::Find || a.v==Verb::Language) {
        if(a.v==Verb::Language){
            if(!typing)ui.editor.focus(query);
            ui.english=!ui.english;
        }else ui.editor.point(query,a.pane,ui.mx,typing,shift());
        typing=true;return true;
    }
    typing=false;
    if (a.v==Verb::Clear) {query.clear();return true;}
    return false;
}
void pageDirections(Rect r,int first,int count,int total,int pane=0) {
    if(total<=count || count<=0)return;
    auto& c=canvas();
    tubeKey({r.x,r.y,35,r.h},{Verb::Prev,0,pane},"<",false,tr("Предыдущая страница","Previous page"),first>0);
    int last=std::min(first+count,total);
    Str span=num(first+1);
    if(last>first+1)span+="-"+num(last);
    c.text({r.x+39,r.y,r.w-78,r.h},span+" / "+num(total),olive,1);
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
