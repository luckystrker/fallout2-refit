// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace preview {
long scrolledX=0,scrolledY=0,focused=-1;
long redrawTile=-1,centerCalls=0,blockedCenter=-1;
namespace func {
long map_scroll(long x,long y){scrolledX+=x;scrolledY+=y;return 0;}
long tile_set_center(long tile,long){
    ++centerCalls;focused=tile;
    if(tile==blockedCenter)return -1;
    if(tile!=redrawTile)return 0;
    projectionX+=24;projectionY-=12;
    return -1;
}
long gmouse_scrolling_is_enabled(){return 1;}
long tile_num(long x,long y,long){
    int best=-1;long distance=100000;
    for(int r=0;r<200;r++)for(int c=0;c<200;c++){
        long ax=0,ay=0;int n=r*200+c;tile_coord(n,&ax,&ay);
        int d=std::abs(x-ax-16)+2*std::abs(y-ay-8);
        if(d<distance){distance=d;best=n;}
    }
    return best;
}
}
}
