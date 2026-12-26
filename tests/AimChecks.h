// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace scene {
using namespace refit;
void aimed(){
    enabled=true;preview::flags=sfall::COMBAT|sfall::PCOMBAT;
    world::num_windows=1;game::allowWindows=true;
    int win=game::win_add(240,110,504,309,black,fo::WinFlags::Exclusive);
    auto& a=aimView;
    a=AimView{};a.native=win;a.target=friend1;a.open=true;
    int ys[]={36,102,165,230};
    int chances[]={58,32,72,74,93,62,72,74};
    for(int i=0;i<4;++i){a.note(33,ys[i],chances[i]);a.note(453,ys[i],chances[4+i]);}
    check(a.available() && mode()==Screen::Aim,"All eight native results");
    Canvas target;target.reset(504,309);
    target.decal(118,0,0);
    int photo=-1;
    for(auto& picture:preview::files){
        if((picture.first>>16)!=0x140)continue;
        auto& frame=sprites.get(picture.first);
        if(frame.width==170 && frame.height==225){photo=picture.first;break;}
    }
    check(photo!=-1,"Called-shot art");
    auto& frame=sprites.get(photo);
    target.patch(frame,{0,0,170,225},{168,31,170,225});
    target.scaleTo(lookup(win)->surface,504,309);
    beginView(Screen::Aim);show("aim");
    int parts[]={0,6,2,4,3,7,1,5};
    for(int n=0;n<8;++n){
        ui.lock=false;a.result=-1;
        choose({Verb::AimPart,n});
        check(a.result==n && a.location[n]==parts[n] && a.chance[n]==chances[n],"Row returns matching body part");
        a.result=-1;ui.lock=false;press(DIK_1+n);
        check(a.result==n,"Numeric selection");
    }
    ui.lock=false;a.result=-1;a.select=4;press(DIK_RIGHT);press(DIK_DOWN);press(DIK_RETURN);
    check(a.result==1,"Keyboard selection");a.result=-1;ui.lock=false;
    press(DIK_ESCAPE);check(a.result==27,"Cancel aim");
    ui=Panel{};current=nullptr;a=AimView{};
    game::win_delete(win);game::allowWindows=false;
    enabled=false;preview::flags=0;
}
}
