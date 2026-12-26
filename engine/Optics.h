// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace refit {
int sceneId(){return world::getInt(FO_VAR_display_win);}
int scaleLevel(int value,int automatic){
    return value?sizes[limit(value,1,5)]:automatic;
}
// An affine view of the engine's current map buffer. Only the map window
// enters this transform. All UI windows remain in native screen coordinates.
struct Projection {
    Rect bounds;
    int zoom=100,cropX=0,cropY=0;
    static int floorRatio(int a,int b){return a>=0?a/b:-((-a+b-1)/b);}
    int scaled(int length)const{return -floorRatio(-length*zoom,100);}
    // cropX/Y are the top left corner in the enlarged image. Clamp to
    // the actual image, including its final partially covered pixel.
    bool pan(int dx,int dy){
        int x=limit(cropX+dx,0,scaled(bounds.w)-bounds.w);
        int y=limit(cropY+dy,0,scaled(bounds.h)-bounds.h);
        if(x==cropX && y==cropY)return false;
        cropX=x;cropY=y;return true;
    }
    void set(Rect area,int percent){
        bounds=area;zoom=limit(percent,100,200);
        cropX=scaled(area.w/2)-area.w/2;
        cropY=scaled(area.h/2)-area.h/2;
    }
    int fromX(int x)const{return bounds.x+floorRatio((x-bounds.x+cropX)*100,zoom);}
    int fromY(int y)const{return bounds.y+floorRatio((y-bounds.y+cropY)*100,zoom);}
    int toX(int x)const{return bounds.x+scaled(x-bounds.x)-cropX;}
    int toY(int y)const{return bounds.y+scaled(y-bounds.y)-cropY;}
    Point world(Point p)const{return {fromX(p.x),fromY(p.y)};}
    Point screen(Point p)const{return {toX(p.x),toY(p.y)};}
    Rect project(Rect r)const{
        return {toX(r.x),toY(r.y),toX(r.right())-toX(r.x),toY(r.bottom())-toY(r.y)};
    }
};
struct WorldPaint {
    Projection transform;
    Canvas marks;
    std::vector<Byte> scratch;
    std::vector<int> sourceColumns;
    bool live=false,passive=false,painted=false,dirty=false;
    int windowId=-1;
    void clear(){
        if(painted){
            std::fill(marks.px.begin(),marks.px.end(),Byte(0));
            painted=false;dirty=true;
        }
    }
    void refresh(){
        if(dirty && live && windowId>0 && lookup(windowId)){
            dirty=false;
            game::win_draw(windowId);
        }
    }
    void release(bool keepView=false){
        if(!live && !passive)return;
        // Native confirmations can expose the map as often as they redraw
        // the cursor. Keep projecting it, without gestures or tactical ink.
        passive=keepView && transform.zoom!=100 && windowId>0 && windowId==sceneId() && lookup(windowId);
        bool repaint=painted || dirty || (!passive && transform.zoom!=100);
        live=dirty=painted=false;
        if(passive){
            if(repaint)game::win_draw(windowId);
            return;
        }
        marks=Canvas{};transform=Projection{};
        int id=windowId;windowId=-1;
        if(repaint && id>0 && id==sceneId() && lookup(id))game::win_draw(id);
    }
    void columns(){
        auto& area=transform.bounds;
        sourceColumns.resize(area.w);
        for(int x=0;x<area.w;++x)sourceColumns[x]=transform.fromX(x+area.x)-area.x;
    }
    bool pan(int dx,int dy){
        if(!live || !transform.pan(dx,dy))return false;
        if(dx)columns();
        clear();dirty=true;
        return true;
    }
    bool pin(Point source,Point screen){
        return pan(transform.toX(source.x)-screen.x,transform.toY(source.y)-screen.y);
    }
    bool attach(int zoom){
        auto* w=lookup(sceneId());
        if(!w || w->wID<=0 || !w->surface || w->width<64 || w->height<64 ||
            w->width>8192 || w->height>8192 || (w->flags&fo::WinFlags::Hidden)){
            release();return false;
        }
        if(live && windowId==w->wID && transform.zoom==zoom && marks.w==screenW() &&
            marks.h==screenH() && transform.bounds.w==w->width && transform.bounds.h==w->height &&
            w->wRect.left==transform.bounds.x && w->wRect.top==transform.bounds.y)return true;
        windowId=w->wID;passive=false;live=dirty=true;
        transform.set({w->wRect.left,w->wRect.top,w->width,w->height},zoom);
        marks.reset(screenW(),screenH(),0);painted=false;
        columns();
        return true;
    }
    // Only the requested GNW rectangle is composed, including when the engine
    // asks for the background beneath the cursor or repaints exposed windows.
    Byte* compose(int id,Byte* surface,int& pitch,int x,int y,int w,int h){
        if(id!=windowId || !surface || (!live && !(passive && id==sceneId())) ||
            (!painted && transform.zoom==100))return surface;
        const auto& region=transform.bounds;
        auto* win=lookup(id);
        if(!win || !win->surface || win->width!=region.w || win->height!=region.h ||
            win->wRect.left!=region.x || win->wRect.top!=region.y ||
            w<=0 || h<=0 || x<region.x || y<region.y || x+w>region.right() || y+h>region.bottom() ||
            x<0 || y<0 || x+w>marks.w || y+h>marks.h)return surface;
        if(scratch.size()<size_t(w)*h)scratch.resize(size_t(w)*h);
        for(int row=0;row<h;++row){
            auto* src=win->surface+(transform.fromY(y+row)-region.y)*win->width;
            auto* out=scratch.data()+row*w;
            auto* overlay=marks.px.data()+(y+row)*marks.w+x;
            const int* u=sourceColumns.data()+x-region.x;
            if(transform.zoom==100)std::memcpy(out,surface+row*pitch,w);
            else for(int col=0;col<w;++col)out[col]=src[u[col]];
            if(painted)for(int col=0;col<w;++col)if(overlay[col])out[col]=overlay[col];
        }
        pitch=w;
        return scratch.data();
    }
};
WorldPaint lens;
unsigned char* fieldPixels(long id,unsigned char* surface,long& pitch,long x,long y,long w,long h){
    int size=pitch;
    Byte* result=lens.compose(id,surface,size,x,y,w,h);pitch=size;
    return result;
}
Point mapMouse(int x,int y){
    if(!lens.live || !lens.transform.bounds.inside(x,y))return {x,y};
    return lens.transform.world({x,y});
}
Point mapCell(int tile){return lens.transform.screen(hexPos(tile));}
bool insideMap(int x,int y){return lens.live && lens.transform.bounds.inside(x,y);}
int cursorTile(int x,int y){
    auto q=mapMouse(x,y);
    return game::tile_num(q.x,q.y,floorNo());
}
struct PointerBitmap {
    std::vector<Byte> output[2];
    int current=0;
    Byte* size(Byte* pixels,long& width,long& height,long& pitch,long& hotX,long& hotY,int scale){
        if(scale==100 || !pixels || width<=0 || height<=0 || pitch<width || width>512 || height>512)return pixels;
        scale=limit(scale,100,200);
        int w=std::max(1L,(width*scale+50)/100),h=std::max(1L,(height*scale+50)/100);
        // The current cursor stays alive until GNW releases it on the next change.
        auto& result=output[current^=1];
        result.resize(w*h);
        for(int row=0;row<h;++row)for(int col=0;col<w;++col)
            result[row*w+col]=pixels[(row*height/h)*pitch+(col*width/w)];
        hotX=(hotX*w+width/2)/width;hotY=(hotY*h+height/2)/height;
        width=pitch=w;height=h;return result.data();
    }
};
PointerBitmap pointerBitmap;
int pointerPercent(){
    return scaleLevel(option(MouseScale),screenW()>=2240?175:screenW()>=1680?125:100);
}
} // namespace refit
