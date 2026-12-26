// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace refit {
bool coordinateMapping=true;
bool edgeControl=true;
struct FieldCamera {
    int level=0,applied=-1,lastTile=-1,lastTurn=-1;
    int dx=0,dy=0,travel=0,lastZoom=100;
    int width=0,height=0;
    Projection parked;
    int parkedTile=-1,parkedFloor=-1;
    Point pivot,underPivot;
    bool zooming=false;
    bool held=false,released=false,entering=true;
    int tapX=0,tapY=0;
    DWORD tapped=0;
    void tap(Command id){
        if(id<North || id>East)return;
        if(nowMs()-tapped>=145)tapX=tapY=0;
        if(id==West || id==East)tapX=id==West?-1:1;
        if(id==North || id==South)tapY=id==North?-1:1;
        tapped=nowMs();
    }
    void resetPan(){
        held=released=false;
        dx=dy=travel=tapX=tapY=0;
        tapped=0;
    }
    DWORD started=0,scrolled=0,manual=0,redraw=0;
    bool captureMiddle(long x,long y,bool down){
        if(!lens.live || !worldInputAllowed()){
            held=released=false;dx=dy=0;return false;
        }
        if(down && !held){held=true;dx=dy=travel=0;started=nowMs();}
        if(held && down){
            dx=limit(dx-int(x),-10000,10000);dy=limit(dy-int(y),-10000,10000);
            travel+=std::abs(x)+std::abs(y);
            if(travel>5)manual=nowMs();
        }
        if(!down && held){
            if(travel<6 && nowMs()-started<=300)field.queueCommand(ChangeHand);
            held=false;released=true;
        }
        return true;
    }
    void cancel(bool keepView=false){
        resetPan();lastTile=lastTurn=-1;
        if(lens.live){
            parked=lens.transform;
            parkedTile=world::getInt(FO_VAR_tile_center_tile);
            parkedFloor=floorNo();
        }
        zooming=false;
        lens.release(keepView);
    }
    bool wheel(int delta){
        if(!coordinateMapping || !lens.live || !worldInputAllowed())return false;
        int current=level?level:1;
        int next=limit(current+(delta>0?1:-1),1,5);
        if(current==next)return true;
        level=next;
        long x=0,y=0;fieldPointer.read(x,y);
        pivot={int(x),int(y)};
        zooming=lens.transform.bounds.inside(pivot.x,pivot.y);
        if(zooming)underPivot=lens.transform.world(pivot);
        manual=nowMs();
        return true;
    }
    bool onMap(Obj* p,int margin=25)const{
        if(!shown(p))return false;
        Point q=mapCell(p->tile);
        int z=fieldZoom(),head=turnMargin(z)+44*lens.transform.zoom/100;
        int side=std::max(margin,74*z/1000);
        return q.x>=side && q.y>=margin+head && q.x+side<width && q.y+margin<height;
    }
    bool place(Obj* who){
        if(!shown(who) || !lens.live)return false;
        // Mash HRP may clamp or redraw the viewport and still return -1.
        // Never retry against a projection that the first call just changed.
        auto before=hexPos(who->tile);
        int result=game::tile_set_center(who->tile,1);
        auto after=hexPos(who->tile);
        // The HRP can stop at the last valid map center. Even then there
        // may be several hundred pixels of the zoomed scene left to pan.
        const auto& view=lens.transform;
        Point middle{view.bounds.cx(),(view.bounds.y+height+turnMargin(fieldZoom()))/2+18*view.zoom/100};
        bool shifted=view.zoom>100 && view.bounds.inside(after.x,after.y) && lens.pin(after,middle);
        if(!shifted && result<0 && before.x==after.x && before.y==after.y)return false;
        lens.dirty=true;return true;
    }
    bool focus(Obj* who,bool force=false){
        if(force)manual=nowMs();
        else if(onMap(who) || held || (manual && nowMs()-manual<1200))return false;
        return place(who);
    }
    void pan(FieldWindows& pane,int bottom){
        if(!lens.live || !worldInputAllowed() || !game::gmouse_scrolling_is_enabled())return;
        int x=int(keys.held(East))-int(keys.held(West));
        int y=int(keys.held(South))-int(keys.held(North));
        bool drag=held || released;
        // Both edges of a short key press may arrive before the next map
        // frame. Give each such press one step, never an extra step on hold.
        if(!drag && nowMs()-tapped<145){
            if(!x)x=tapX;
            if(!y)y=tapY;
        }else tapX=tapY=0;
        if(!drag && edgeControl && option(EdgeScroll) && pane.hover==Dock::None && !pane.left && !pane.right){
            if(!x)x=pane.x<=0?-1:pane.x>=screenW()-1?1:0;
            if(!y)y=pane.y<=0?-1:pane.y>=screenH()-1?1:0;
        }
        int ux=std::max(10,32*lens.transform.zoom/100);
        int uy=std::max(8,24*lens.transform.zoom/100);
        if(drag){
            // The native scroll routine copies one exposed strip per axis.
            x=limit(dx/ux,-1,1);y=limit(dy/uy,-1,1);
            if(!x && !y && released){
                if(std::abs(dx)*2>=ux)x=dx>0?1:-1;
                if(std::abs(dy)*2>=uy)y=dy>0?1:-1;
                if(!x && !y){released=false;dx=dy=0;}
            }
        }
        if(!x && !y)return;
        manual=nowMs();
        if(nowMs()-scrolled<DWORD(drag?33:34+(10-option(ScrollRate))*8))return;
        tapX=tapY=0;
        int tile=world::getInt(FO_VAR_tile_center_tile);
        auto before=hexPos(tile);
        int result=game::map_scroll(x,y);
        if(result==-2)return;
        if(lens.transform.zoom>100 && validHex(tile)){
            auto after=hexPos(tile);
            // Scroll any blocked axis within the already rendered buffer.
            lens.pan(before.x==after.x?x*ux:0,before.y==after.y?y*uy:0);
        }
        if(drag){dx-=x*ux;dy-=y*uy;if(!held){dx=dy=0;released=false;}}
        scrolled=nowMs();lens.dirty=true;
    }
    void begin(FieldWindows& pane,int bottom){
        bool changed=applied!=option(WorldScale);
        if(changed){applied=option(WorldScale);level=applied;zooming=false;}
        int z=coordinateMapping?scaleLevel(level,100):100;
        width=screenW();height=bottom;
        bool returning=!lens.live && !entering && !changed && parked.zoom==z &&
            parkedTile==world::getInt(FO_VAR_tile_center_tile) && parkedFloor==floorNo();
        if(!lens.attach(z))return;
        auto& view=lens.transform;
        if(zooming)lens.pin(underPivot,pivot);
        else if(returning && parked.bounds.w==view.bounds.w && parked.bounds.h==view.bounds.h)
            lens.pan(parked.cropX-view.cropX,parked.cropY-view.cropY);
        zooming=false;
        height=std::min(height,lens.transform.bounds.bottom());
        if(lastZoom!=z){lastZoom=z;lens.dirty=true;}
        pan(pane,bottom);
        auto* actor=player();
        if((entering || changed) && shown(actor)){
            entering=false;
            if(!inFight() && !onMap(actor,44))focus(actor,true);
        }
        if(inFight() && option(SmartCamera)){
            auto* next=world::combat_turn_obj;
            if(!next && (sfall::GetLoopFlags()&sfall::PCOMBAT))next=actor;
            if(next && next->id!=lastTurn){
                lastTurn=next->id;
                if(isMember(next) || (shown(next) && lineVisible(next)))focus(next);
            }
        }else if(!inFight()){
            lastTurn=-1;
            if(option(Follow) && lastTile>=0 && lastTile!=actor->tile && !held && (!manual || nowMs()-manual>1100)){
                place(actor);
            }
        }
        lastTile=actor->tile;
        // Partial updates in GNW are expressed in original map coordinates.
        // Cover moved pixels outside the invalidated region when zoomed.
        if(z!=100 && nowMs()-redraw>=30){redraw=nowMs();lens.dirty=true;}
    }
};
FieldCamera camera;
bool fieldMotion(long dx,long dy,bool middle){
    return enabled && camera.captureMiddle(dx,dy,middle);
}
bool mapZoomActive(){return lens.live && lens.transform.zoom!=100 && worldInputAllowed();}
// GNW hit-tests its own windows in display coordinates, even when the
// map cursor has been projected into the world for inspection or movement.
void screenCursor(long& x,long& y){
    if(mapZoomActive())game::mouse_get_position(&x,&y);
}
void mapClip(long& left,long& top,long& right,long& bottom){
    if(!mapZoomActive())return;
    auto& v=lens.transform;
    left=v.toX(left);top=v.toY(top);
    right=v.toX(right+1)-1;bottom=v.toY(bottom+1)-1;
}
#ifndef REFIT_PREVIEW
// The regular game cursor is a separate GNW image. Keep the hot spot and
// transparent key, including when an animated cursor replaces the previous one.
static long __stdcall onCursor(Byte* data,long w,long h,long pitch,long x,long y,long key){
    if(enabled && data)data=pointerBitmap.size(data,w,h,pitch,x,y,pointerPercent());
    return game::mouse_set_shape(data,w,h,pitch,x,y,key);
}
static __declspec(naked) void cursorCall(){
    __asm {
        pushad
        push dword ptr [esp+44]
        push dword ptr [esp+44]
        push dword ptr [esp+44]
        push ecx
        push ebx
        push edx
        push eax
        call onCursor
        mov [esp+28],eax
        popad
        retn 12
    }
}
static void __stdcall onPosition(long* mx,long* my){
    game::mouse_get_position(mx,my);
    if(!mx || !my || !mapZoomActive())return;
    Point q=mapMouse(*mx,*my);*mx=q.x;*my=q.y;
}
static __declspec(naked) void worldPositionCall(){
    __asm {
        pushad
        push edx
        push eax
        call onPosition
        popad
        retn
    }
}
bool ownsEdges(){return lens.live && worldInputAllowed();}
static __declspec(naked) void edgesCall(){
    __asm {
        pushad
        call ownsEdges
        test al,al
        popad
        jz native
        mov eax,-1
        retn
native:
        jmp fo::funcoffs::gmouse_check_scrolling_
    }
}
// Check each known 1.02d call site before redirecting a group. If another
// renderer already handles one, preserve it and fall back to 100% map scale.
bool atCall(DWORD address,DWORD target){
    auto* p=reinterpret_cast<const Byte*>(address);
    long relative;std::memcpy(&relative,p+1,4);
    return p[0]==0xE8 && address+5+relative==target;
}
void installFieldCamera(){
    // check_move and object_under_mouse fetch the mouse again after
    // gmouse_handle_event. Converting just the hover hex sends the player
    // to the original, unscaled position and selects a different object.
    std::initializer_list<DWORD> positions={0x418014,0x442D89,0x443205,0x44B6C5,0x44BE14,0x44BEA2,0x44C659,0x44CAAB,0x44CEE1};
    std::initializer_list<DWORD> edgeSites={0x44B6E0,0x44BE2D,0x44BEBB};
    for(auto id:positions)if(!atCall(id,fo::funcoffs::mouse_get_position_))coordinateMapping=false;
    for(auto id:edgeSites)if(!atCall(id,fo::funcoffs::gmouse_check_scrolling_))edgeControl=false;
    coordinateMapping=coordinateMapping && edgeControl;
    if(coordinateMapping)sfall::HookCalls(worldPositionCall,positions);
    if(edgeControl)sfall::HookCalls(edgesCall,edgeSites);
    if(atCall(0x44C9AA,fo::funcoffs::mouse_set_shape_))sfall::HookCall(0x44C9AA,cursorCall);
    if(diagnostics)trace("camera mapping "+num(coordinateMapping)+" edges "+num(edgeControl));
}
#endif
} // namespace refit
