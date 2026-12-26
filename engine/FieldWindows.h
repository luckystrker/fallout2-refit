// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace refit {
// Field widgets have independent native rectangles. The central map keeps its
// own mouse events, including held buttons while dragging a path.
enum class Dock { None, Bar, Belt, Log, Ammo, Modes, Tools, Crew, Orders, Member, Turns, List, Menu, Labels, Count };
constexpr int docks=int(Dock::Count);
// Keep the entire top band available to the initiative cards. This also
// applies on the first combat frame, before those cards have been painted.
int turnMargin(int scale){return inFight() && option(Initiative)?77*scale/1000:0;}
// Mash's windowed mode can deliver a mouse button in the same device poll
// as a large move. At that point the game still reports the *previous* hex.
// Only use client coordinates for hits after checking that both cursors agree.
// Relative input and full-screen modes keep the engine's coordinate system.
struct FieldPointer {
    int matches=0,lastX=-1,lastY=-1;
    DWORD agreed=0;
    void reset(){matches=0;lastX=lastY=-1;agreed=0;}
    bool windowed=false;
    static bool convert(int& x,int& y,int w,int h){
        if(w<=0 || h<=0 || x<0 || y<0 || x>=w || y>=h)return false;
        x=int(int64_t(x)*screenW()/w);y=int(int64_t(y)*screenH()/h);
        return true;
    }
    bool absolute()const{return windowed && matches>=2;}
    bool aligned(int x,int y,int cx,int cy)const{
        return std::abs(x-cx)<=3 && std::abs(y-cy)<=3;
    }
    bool reliable(int x,int y,DWORD now)const{
        // GNW can poll the keyboard several times between two mouse updates.
        // During a single jump, the game cursor stays at the last confirmed
        // point while the OS cursor is already pressing a new button.
        return absolute() || (windowed && lastX>=0 && now-agreed<=105 && aligned(x,y,lastX,lastY));
    }
    void observe(int x,int y,int clientX,int clientY,DWORD now=nowMs()){
        if(aligned(x,y,clientX,clientY)){
            matches=std::min(4,matches+1);
            if(absolute()){lastX=x;lastY=y;agreed=now;}
        }else matches=std::max(0,matches-1);
    }
    void read(long& x,long& y,bool sample=false){
        game::mouse_get_position(&x,&y);
#ifndef REFIT_PREVIEW
        if(!windowed)return;
        HWND handle=(HWND)world::getInt(FO_VAR_GNW95_hwnd);
        RECT r{};POINT point{};
        if(!handle || GetForegroundWindow()!=handle || !GetClientRect(handle,&r) ||
           !GetCursorPos(&point) || !ScreenToClient(handle,&point)){reset();return;}
        int cx=point.x,cy=point.y;
        if(!convert(cx,cy,r.right,r.bottom))return;
        auto now=nowMs();
        if(sample)observe(x,y,cx,cy,now);
        bool direct=reliable(x,y,now);
        if(direct){x=cx;y=cy;}
#endif
    }
};
FieldPointer fieldPointer;
struct FieldWindows {
    Panel windows[docks];
    Surface tooltip,dragged;
    Dock hover=Dock::None,capture=Dock::None;
    Act press,over;
    bool moved=false,left=false,right=false,changed=true;
    int downX=0,downY=0,x=0,y=0;
    Str tip;
    DWORD hoverAt=0;
    Panel& operator[](Dock id){return windows[int(id)];}
    bool exists(Dock id){return (*this)[id].surface.ready();}
    void hide(Dock id){
        auto& w=(*this)[id];
        if(w.surface.id!=-1){w.surface.destroy();w.areas.clear();w.pressed=w.over={};}
        if(hover==id){hover=Dock::None;over={};tip.clear();tooltip.destroy();}
        if(capture==id){capture=Dock::None;press={};moved=false;dragged.destroy();}
    }
    void cancelPress(){
        for(auto& p:windows)p.pressed={};
        press={};capture=Dock::None;moved=false;changed=true;
        dragged.destroy();
        // Leave the button latch in place. Its release is ours even after
        // the player changes character, equipment or overlay.
    }
    void clear(bool keepBar=false){
        for(int i=1;i<docks;++i){
            if(keepBar && Dock(i)==Dock::Bar){
                auto& bar=windows[i];
                bar.areas.clear();bar.over=bar.pressed={};
            }else hide(Dock(i));
        }
        tooltip.destroy();dragged.destroy();left=right=moved=false;
        capture=hover=Dock::None;
        press=over={};tip.clear();changed=true;
    }
    Dock at(int sx,int sy){
        int index=-1;
        Dock hit=Dock::None;
        for(int i=1;i<docks;++i){
            auto& s=windows[i].surface;
            if(!s.ready() || !s.rect.inside(sx,sy))continue;
            // Isolated text labels pass the empty pixels through to the map.
            if(i==int(Dock::Labels) && windows[i].hit(s.localX(sx),s.localY(sy)).action.v==Verb::None)continue;
            if(int(world::window_index[s.id])>index){index=world::window_index[s.id];hit=Dock(i);}
        }
        if(hit==Dock::None && (*this)[Dock::Labels].hit(sx,sy).action.v!=Verb::None)return Dock::Labels;
        return hit;
    }
    Hotspot point(int sx,int sy){
        x=sx;y=sy;
        auto hit=at(x,y);
        if(hover!=hit){(*this)[hover].over={};hover=hit;changed=true;}
        auto& p=(*this)[hit];
        p.mx=hit==Dock::Labels?x:p.surface.localX(x);
        p.my=hit==Dock::Labels?y:p.surface.localY(y);
        auto h=p.hit(p.mx,p.my);
        if(tip!=h.hint || over!=h.action){
            over=h.action;tip=h.hint;hoverAt=nowMs();
            changed=true;tooltip.destroy();
        }
        p.over=over;
        if(capture!=Dock::None && left && std::abs(x-downX)+std::abs(y-downY)>5)moved=true;
        return h;
    }
    void updatePoint(bool sample=false){
        long mx=0,my=0;fieldPointer.read(mx,my,sample);point(mx,my);
    }
    Rect box(Dock id){return (*this)[id].surface.rect;}
    bool prepare(Surface& s,Rect where,int w,int h,bool mask=false){
        if(where.w<=0 || where.h<=0 || where.x<0 || where.y<0 ||
            where.right()>screenW() || where.bottom()>screenH())return false;
        if(s.ready() && s.rect.x==where.x && s.rect.y==where.y && s.rect.w==where.w && s.rect.h==where.h &&
            s.raster.w==w && s.raster.h==h)return true;
        s.destroy();
        int flags=fo::WinFlags::DontMoveTop|(mask?fo::WinFlags::Transparent:0);
        return s.create(w,h,where,flags);
    }
    template<class Draw>
    bool paint(Dock dock,Rect where,int w,int h,Draw draw,bool mask=false){
        auto& p=(*this)[dock];
        if(!prepare(p.surface,where,w,h,mask)){hide(dock);return false;}
        p.areas.clear();
        if(mask)p.surface.raster.fill({0,0,w,h},0);
        draw(p);p.surface.show();
        return true;
    }
    void hint(){
        bool overPopup=hover==Dock::Bar && (exists(Dock::Tools) || exists(Dock::Modes) ||
            exists(Dock::Ammo) || exists(Dock::Log));
        bool overCrew=hover==Dock::Crew && (exists(Dock::Member) || exists(Dock::Orders));
        if(overPopup || overCrew || tip.empty() || moved || capture!=Dock::None || nowMs()-hoverAt<DWORD(tooltipDelay)){
            tooltip.destroy();return;
        }
        if(tooltip.ready())return;
        Font f;
        int z=fieldZoom(),maxW=std::min(414,screenW()*1000/z-12);
        auto lines=wrap(tip,maxW-34);
        int w=136,step=fontHeight()+2;
        for(const auto& line:lines)w=std::max(w,widthOf(line)+34);
        w=std::min(w,maxW);
        int h=std::min(screenH()*1000/z-12,28+int(lines.size())*step);
        int tw=w*z/1000,th=h*z/1000;
        int tx=limit(x-tw/2,2,screenW()-2-tw);
        int ty=y-th-22>0?y-th-22:y+24;
        if(hover==Dock::Bar)ty=box(hover).y-th-5;
        if((hover==Dock::Belt || hover==Dock::Crew) && exists(hover)){
            auto side=box(hover);
            int beside=hover==Dock::Belt?side.x-tw-4:side.right()+4;
            if(beside>=2 && beside+tw<=screenW()-2){
                tx=beside;
                int bottom=exists(Dock::Bar)?box(Dock::Bar).y:screenH();
                ty=limit(y-th/2,2,std::max(2,bottom-4-th));
            }
        }
        Rect where{tx,limit(ty,0,screenH()-th),tw,th};
        if(!prepare(tooltip,where,w,h))return;
        auto& c=tooltip.raster;
        c.glass({0,0,w,h});
        bool heading=tip.find('\n')!=Str::npos;
        for(int i=0;i<int(lines.size()) && 14+(i+1)*step<=h-12;++i)
            c.text({17,14+i*step,w-34,step},lines[i],heading && i==0?brass:green);
        tooltip.show();
    }
    void showDrag(){
        if(!moved || press.v!=Verb::HotSlot || !left || !player()){dragged.destroy();return;}
        int z=fieldZoom(),w=50*z/1000,h=38*z/1000;
        Rect target{limit(x+10,0,screenW()-w),limit(y-h-5,0,screenH()-h),w,h};
        if(dragged.ready() && dragged.rect.x==target.x && dragged.rect.y==target.y)return;
        if(!prepare(dragged,target,50,38))return;
        drawSlot(dragged.raster,{0,0,50,38},shortcut(player(),press.n),press.n,true,true,false);
        dragged.show();
    }
};
struct Gesture {
    Act a,b;
    bool right=false,ctrl=false,drag=false;
    FieldOwner owner;
    DWORD when=0;
};
bool blockedByGame(){
    for(int i=int(world::num_windows)-1;i>0 && i<50;--i){
        auto* w=world::window[i];
        if(!w || (w->flags&fo::WinFlags::Hidden) || w->wID==world::getInt(FO_VAR_display_win) || w->wID==world::interfaceWindow)continue;
        if(w->flags&fo::WinFlags::Exclusive)return true;
    }
    return false;
}
} // namespace refit
