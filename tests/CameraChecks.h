// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace scene {
using namespace refit;
void optics(){
    // Odd-sized windows with non-zero origins must never sample a pixel
    // before or beyond the map, even at the four limits of a zoomed view.
    for(int z=100;z<=200;z+=25)for(int dx:{-4096,0,4096})for(int dy:{-4096,0,4096}){
        Rect area{15,27,1365,747};Projection projection;
        projection.set(area,z);projection.pan(dx,dy);
        bool valid=true;
        for(int i=area.x;i<area.right();++i){
            int src=projection.fromX(i);
            valid&=src>=area.x && src<area.right() && projection.toX(src)<=i && projection.toX(src+1)>i;
        }
        for(int i=area.y;i<area.bottom();++i){
            int src=projection.fromY(i);
            valid&=src>=area.y && src<area.bottom() && projection.toY(src)<=i && projection.toY(src+1)>i;
        }
        check(valid,"Clipped zoom samples stay in their original map and hit the same point");
    }
    enterField();
    check(lens.live && lens.windowId==sceneId(),"Bind to the actual world window");
    int originalWidth=deck.pane.box(Dock::Bar).w;
    auto* win=lookup(sceneId());
    for(int y=0;y<win->height;++y)for(int x=0;x<win->width;++x)
        win->surface[y*win->width+x]=Byte(1+(x*7+y*3)%254);
    for(int z=100;z<=200;z+=25){
        check(lens.attach(z),"Attach zoom level");
        auto t=lens.transform;
        bool exact=true;
        for(int x=0;x<1280;++x){
            int source=t.fromX(x);
            if(source<0 || source>=1280 || t.toX(source)>x || t.toX(source+1)<=x)exact=false;
        }
        for(int y=0;y<720;++y){
            int source=t.fromY(y);
            if(source<0 || source>=720 || t.toY(source)>y || t.toY(source+1)<=y)exact=false;
        }
        check(exact,"Every visible position samples the same map pixel as hit-testing");
        int tile=20295;
        auto point=mapCell(tile);
        check(cursorTile(point.x,point.y)==tile,"Same world cell under cursor");
        long pitch=win->width;int startX=525,startY=280;
        Byte* source=win->surface+startY*pitch+startX;
        auto* buffer=fieldPixels(sceneId(),source,pitch,startX,startY,405,133);
        for(int j=0;j<133;j+=12)for(int i=0;i<405;i+=27)
            exact&=buffer[j*pitch+i]==win->surface[t.fromY(startY+j)*win->width+t.fromX(startX+i)];
        check(exact,"Partial map refresh through original canvas with zoom");
        long other=win->width;
        check(fieldPixels(world::interfaceWindow,source,other,startX,startY,4,4)==source && other==win->width,"Separate UI pitch");
    }
    Byte source[]={1,2,3,254,4,5,6,254};
    long w=3,h=2,pitch=4,hx=1,hy=1;
    Byte* result=pointerBitmap.size(source,w,h,pitch,hx,hy,200);
    check(w==6 && h==4 && pitch==6 && hx==2 && hy==2 && result[0]==1 && result[23]==6,"Scale cursor with matching hotspot");
    preview::mx=510;preview::my=374;camera.level=1;deck.update(true);
    check(wheel(120),"Wheel over map changes world size");
    deck.update(true);
    check(lens.transform.zoom==125 && deck.pane.box(Dock::Bar).w==originalWidth,"One step, stable HUD");
    auto mouse=mapMouse(510,374);
    check(mouse.x==510 && mouse.y==374,"Zoom the map around the pointer");
    preview::scrolledX=preview::scrolledY=0;camera.scrolled=0;
    check(key(DIK_W,true),"WASD press captured");deck.update(true);key(DIK_W,false);
    check(preview::scrolledY==-1 && preview::scrolledX==0,"WASD direction");
    camera.scrolled=0;
    check(key(DIK_D,true) && key(DIK_D,false),"Short camera stroke");
    deck.update(true);
    check(preview::scrolledX==1 && !camera.tapX,"Pan even if the key was released between renders");
    preview::scrolledX=0;camera.scrolled=0;deck.update(true);
    check(!preview::scrolledX,"Do not repeat an already consumed tap");
    camera.scrolled=0;fieldMotion(90,0,true);deck.update(true);fieldMotion(0,0,false);
    check(preview::scrolledX<0 && field.queue.empty(),"Drag middle to pan");
    fieldMotion(0,0,true);fieldMotion(0,0,false);
    check(fieldInput(-1)=='b',"Short middle click switches weapon");
    preview::focused=-1;
    check(!camera.focus(hero) && preview::focused==-1,"Leave a visible actor alone");
    check(key(DIK_NUMPAD7,true) && key(DIK_NUMPAD7,false),"Numeric Home alias");
    fieldInput(-1);check(preview::focused==hero->tile,"Focus hero on keypad Home");
    camera.manual=0;friend1->tile=202;
    check(camera.focus(friend1) && preview::focused==202,"Follow offscreen actor");
    preview::redrawTile=friend1->tile;preview::focused=-1;preview::centerCalls=0;
    lens.dirty=false;
    check(camera.focus(friend1,true) && preview::focused==friend1->tile && preview::centerCalls==1 && lens.dirty,
        "An HRP redraw returning -1 must not apply a second shift");
    preview::redrawTile=-1;preview::projectionX=preview::projectionY=0;
    // Model the eastern end of Klamath. The map can no longer move,
    // but a lens fixed to the middle would have hidden the player.
    friend1->tile=20101;camera.level=1;deck.update(true);
    auto natural=hexPos(hero->tile);
    preview::projectionX=1010-natural.x;preview::projectionY=396-natural.y;
    preview::mx=1010;preview::my=396;
    for(int z=125;z<=200;z+=25){
        check(wheel(120),"Accept a zoom step near the east boundary");deck.update(true);
        auto pos=mapCell(hero->tile);
        check(lens.transform.zoom==z && pos.x==1010 && pos.y==396 &&
            cursorTile(pos.x,pos.y)==hero->tile,"Keep the same hex under the mouse up to 200 percent");
    }
    long wx=200,wy=220;
    screenCursor(wx,wy);
    check(wx==preview::mx && wy==preview::my,"HUD hit tests use the screen pointer at 200 percent");
    long x0=950,y0=360,x1=1060,y1=450;
    mapClip(x0,y0,x1,y1);
    auto& view=lens.transform;
    check(view.fromX(x0)==950 && view.fromX(x1)==1060 && view.fromX(x1+1)==1061 &&
        view.fromY(y0)==360 && view.fromY(y1)==450 && view.fromY(y1+1)==451,"Inclusive high-res clipping in screen space");
    preview::blockedCenter=hero->tile;preview::centerCalls=0;
    lens.pan(-3000,2000);lens.dirty=false;
    check(!camera.onMap(hero),"Hero can be deliberately panned out of frame");
    check(camera.focus(hero,true) && camera.onMap(hero) && lens.dirty && preview::centerCalls==1,
        "Home can recover a hero beyond the center crop even if HRP rejects the move");
    auto place=mapCell(hero->tile);
    check(cursorTile(place.x,place.y)==hero->tile,"Centered hero and pixel picking agree");
    long stride=win->width;
    auto* sample=fieldPixels(sceneId(),win->surface,stride,0,0,win->width,win->height);
    check(sample[place.y*stride+place.x]==win->surface[396*win->width+1010],"Rebuild the column map after Home");
    camera.cancel();deck.update(true);
    auto resumed=mapCell(hero->tile);
    check(resumed.x==place.x && resumed.y==place.y,"Preserve the zoom framing across a screen or dialog");
    int oldTile=world::getInt(FO_VAR_tile_center_tile);
    world::setInt(FO_VAR_tile_center_tile)=20100;
    camera.scrolled=0;camera.tap(West);deck.update(true);
    check(mapCell(hero->tile).x==resumed.x+64,"Pan across a rendered border when the original viewport is already clamped");
    world::setInt(FO_VAR_tile_center_tile)=oldTile;
    preview::blockedCenter=-1;preview::projectionX=preview::projectionY=0;
    camera.level=0;preview::focused=-1;deck.update(true);
    wx=560;wy=128;screenCursor(wx,wy);
    x0=10;y0=40;x1=991;y1=450;mapClip(x0,y0,x1,y1);
    check(wx==560 && wy==128 && x0==10 && y0==40 && x1==991 && y1==450,"Native dimensions at 100 percent");
    leaveField();check(!lens.live,"Unbind zoom on mode change");
}
}
