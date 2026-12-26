// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace scene {
using namespace refit;
void aimed(){
    for(auto& region:anatomy){
        check(aimCaption(region.title.ru,3)==region.title() && aimCaption(region.title.en,6)==region.title(),"Bilingual anatomy");
        TextSize normal(100);
        check(rawWidth(displayText(region.title()))<=133,"Aiming caption width "+Str(region.title()));
    }
    check(aimCaption("в правую руку",2)==tr("Правая рука","Right arm") &&
        aimCaption("в сенсоры",1)==tr("Сенсоры","Sensors") && aimCaption("Modded arm",4)=="Modded arm",
        "Localize only the known parts, including declined nouns");
    preview::loadMsg(53,"combat");
    int tested=0;
    for(auto& entry:preview::messages)if(entry.first.first==53 && entry.first.second>=1000 && entry.first.second<3000){
        auto caption=aimCaption(entry.second,0);
        if(uiEnglish)check(!usesCyrillic(caption),"English target label "+num(entry.first.second));
        ++tested;
    }
    std::cout<<"Aiming terms     "<<tested<<" game strings passed in "<<(uiEnglish?"EN":"RU")<<"\n";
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
    target.fill({315,38,23,8},amber); // long native label intruding on the picture
    target.scaleTo(lookup(win)->surface,504,309);
    auto oldFid=a.target->artFid;a.target->artFid=photo&4095;
    beginView(Screen::Aim);show("aim");
    for(int i=0;i<8;i++)check(a.junction[i]>70+(i%4)*70 && a.junction[i]<112+(i%4)*70,
        "Each target row has its own connected lead");
    check(a.figure.data==frame.data,"Use the original silhouette without printed-over text");
    a.target->artFid=oldFid;
    check(Str(a.attackVerb(1))==tr("Удар","Strike") && Str(a.attackVerb(2))==a.attackVerb(1) &&
        Str(a.attackVerb(3))==tr("Бросок","Throw") && Str(a.attackVerb(4))==tr("Выстрел","Fire"),"Contextual aimed attack");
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
