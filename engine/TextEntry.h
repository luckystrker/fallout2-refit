// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace refit {
// CP1251 and the English alphabet are single byte in Fallout. Never change
// the OS layout, and never use the clipboard to insert unbounded input.
char typedByte(int key,bool english,bool shifted){
    char c=0;
    const char* map=english?"qwertyuiop[]asdfghjkl;'zxcvbnm,.":"йцукенгшщзхъфывапролджэячсмитьбю";
    if(key>=2 && key<=11)c="1234567890"[key-2];
    if(key>=16 && key<=27)c=map[key-16];
    if(key>=30 && key<=40)c=map[key-18];
    if(key>=44 && key<=52)c=map[key-21];
    if(key==DIK_GRAVE && !english)c=char(184);
    if(key==DIK_SPACE)c=' ';
    if(key==DIK_MINUS || key==DIK_SUBTRACT)c='-';
    if(key==DIK_DECIMAL)c='.';
    if(key==DIK_SLASH)c=english?'/':shifted?',':'.';
    if(shifted && c)c=upper(Str(1,c))[0];
    return c;
}
int keypadDigit(int key){
    switch(key){
        case DIK_NUMPAD0:return DIK_0;
        case DIK_NUMPAD1:case DIK_NUMPAD2:case DIK_NUMPAD3:return DIK_1+key-DIK_NUMPAD1;
        case DIK_NUMPAD4:case DIK_NUMPAD5:case DIK_NUMPAD6:return DIK_4+key-DIK_NUMPAD4;
        case DIK_NUMPAD7:case DIK_NUMPAD8:case DIK_NUMPAD9:return DIK_7+key-DIK_NUMPAD7;
    }
    return key;
}
struct TextEntry {
    int at=-1,anchor=-1,first=0;
    Rect boxes[4]{};
    void clamp(int n){
        at=at<0?n:std::min(at,n);
        anchor=anchor<0?at:std::min(anchor,n);
        first=limit(first,0,at);
    }
    void focus(const Str& value,bool all=false){
        at=int(value.size());anchor=all?0:at;first=0;
    }
    bool key(Str& value,Event e,bool english,int maximum=30){
        int n=int(value.size());clamp(n);
        int k=keypadDigit(e.code);
        if(e.ctrl && (k==DIK_A || k==DIK_F)){focus(value,true);return false;}
        if(e.ctrl && k==DIK_BACK){value.clear();focus(value);return n!=0;}
        int low=std::min(at,anchor),high=std::max(at,anchor);
        if(k==DIK_HOME || k==DIK_END || k==DIK_LEFT || k==DIK_RIGHT){
            if(k==DIK_HOME || k==DIK_END)at=k==DIK_HOME?0:n;
            else if(!e.shift && low!=high)at=k==DIK_LEFT?low:high;
            else {
                bool left=k==DIK_LEFT;
                if(!e.ctrl)at=limit(at+(left?-1:1),0,n);
                else if(left){
                    while(at && value[at-1]==' ')--at;
                    while(at && value[at-1]!=' ')--at;
                }else{
                    while(at<n && value[at]!=' ')++at;
                    while(at<n && value[at]==' ')++at;
                }
            }
            if(!e.shift)anchor=at;
            return false;
        }
        if(e.alt || e.ctrl)return false;
        if(k==DIK_BACK || k==DIK_DELETE){
            if(low==high){
                if(k==DIK_BACK && low)--low;
                if(k==DIK_DELETE && high<n)++high;
            }
            if(low==high)return false;
            value.erase(low,high-low);at=anchor=low;return true;
        }
        char c=typedByte(k,english,e.shift);
        if(!c || n-high+low>=maximum)return false;
        value.replace(low,high-low,1,c);at=anchor=low+1;return true;
    }
    void point(const Str& value,int pane,int x,bool active,bool extend=false){
        if(!active)focus(value);
        if(unsigned(pane)>=4 || boxes[pane].w<=0)return;
        Font face(101);
        auto box=boxes[pane];
        TextSize scale(std::min(textPercent,std::max(100,box.h*100/int(std::max<DWORD>(1,util::GetTextHeight())))));
        int px=x-box.x;
        int n=int(value.size());clamp(n);at=first;
        for(int prev=0;at<n;++at){
            int next=widthOf(value.substr(first,at-first+1));
            if(px<(next+prev+1)/2)break;
            prev=next;
        }
        if(!active || !extend)anchor=at;
    }
    void draw(Canvas& c,Rect r,const Str& value,bool editing,int pane,Byte tone){
        if(unsigned(pane)<4)boxes[pane]=r;
        if(!editing){c.text(r,ellipsis(value,r.w),tone);return;}
        Font face(101);
        TextSize scale(std::min(textPercent,std::max(100,r.h*100/int(std::max<DWORD>(1,util::GetTextHeight())))));
        int n=int(value.size());clamp(n);
        int budget=std::max(1,r.w-3);
        while(first<at && widthOf(value.substr(first,at-first))>budget)++first;
        while(first>0 && widthOf(value.substr(first-1))<=budget)--first;
        int end=n;
        while(end>at && widthOf(value.substr(first,end-first))>budget)--end;
        auto xFor=[&](int i){return r.x+widthOf(value.substr(first,limit(i,first,end)-first));};
        int x=xFor(at),other=xFor(anchor);
        int h=std::min(r.h-2,fontHeight()+2);
        int y=r.y+(r.h-h)/2;
        if(other!=x)c.fill({std::min(other,x),y,std::abs(other-x),h},91);
        c.text(r,value.substr(first,end-first),tone);
        c.fill({x,y,2,h},green);
    }
};
} // namespace refit
