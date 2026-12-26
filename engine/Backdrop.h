// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace refit {
// Cache the last unpressed instrument panel and map projection across the
// engine's nested menus. Never borrow a GNW pixel buffer beyond a paint.
struct ModalBackdrop {
    Surface shade;
    Canvas instruments;
    Rect bounds;
    Projection view;
    int map=-1;
    void clear(){
        shade.destroy();
        shade.raster=Canvas{};
        instruments=Canvas{};bounds={};view={};map=-1;
    }
    void remember(FieldWindows& windows,bool hidden){
        if(!lens.live || lens.windowId<=0)return;
        view=lens.transform;map=lens.windowId;
        auto& bar=windows[Dock::Bar].surface;
        if(hidden || !bar.ready() || !bar.owner->surface){
            instruments=Canvas{};bounds={};return;
        }
        bounds=bar.rect;
        instruments.reset(bounds.w,bounds.h);
        std::memcpy(instruments.px.data(),bar.owner->surface,instruments.px.size());
    }
    void open(Screen k){
        // During travel the scene is gone, but the high-resolution patch
        // can leave a strip of the old status bar below the world chart.
        if(k==Screen::Map){
            int w=screenW(),h=screenH();
            if(w>0 && h>0 && w<=8192 && h<=8192 && int(world::num_windows)<=47 &&
               shade.create(w,h,{0,0,w,h},fo::WinFlags::DontMoveTop))shade.show();
            return;
        }
        if(k==Screen::Title || !sfall::IsGameLoaded() ||
           map<=0 || sceneId()!=map || !player())return;
        int w=screenW(),h=screenH();
        auto* scene=lookup(map);
        Rect r=view.bounds;
        if(!scene || !scene->surface || scene->width!=r.w || scene->height!=r.h ||
           scene->wRect.left!=r.x || scene->wRect.top!=r.y ||
           r.x<0 || r.y<0 || r.right()>w || r.bottom()>h || w>8192 || h>8192 ||
           int(world::num_windows)>47)return;
        if(!shade.create(w,h,{0,0,w,h},fo::WinFlags::DontMoveTop))return;
        auto& c=shade.raster;
        std::vector<int> columns;
        if(view.zoom!=100){
            columns.resize(r.w);
            for(int i=0;i<r.w;++i)columns[i]=view.fromX(i+r.x)-r.x;
        }
        for(int y=r.y;y<r.bottom();++y){
            auto* from=scene->surface+(view.fromY(y)-r.y)*r.w;
            auto* to=c.px.data()+y*w+r.x;
            if(columns.empty())std::memcpy(to,from,r.w);
            else for(int i=0;i<r.w;++i)to[i]=from[columns[i]];
        }
        if(!instruments.px.empty())c.copy(instruments,bounds.x,bounds.y);
        // Modals have one visual focus. Only the inert snapshot is tinted.
        // The game can still update equipment, combat and the native monitor.
        c.dim({0,0,w,h});
        if(bounds.w>0)c.dim(bounds);
        shade.show();
    }
};
ModalBackdrop backdrop;
} // namespace refit
