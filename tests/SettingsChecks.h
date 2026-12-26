// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace scene {
using namespace refit;
void prefs(){
    for(int span:{1,8,13,23,32,34,53,137,220,460,723,1152,1400,2048}){
        int edge=std::min(span/2,13);
        int previous=-1;
        for(int x=0;x<span;++x){
            int s=Canvas::metalSample(x,span,137,edge);
            check(s>=0 && s<137,"Bounded source texture sample");
            if(span>=137 && previous>=0)check(std::abs(s-previous)<=1,"No discontinuity between plate repeats");
            if(x<edge || x>=span-edge)
                check(s==(x<edge?x:137-span+x),"Preserve rivets on both sides of each plate");
            previous=s;
        }
    }
    for(int i=0;i<OptionCount;++i){
        auto& d=optionDefs[i];
        if(d.store==EngineReal)writeReal(d.address,d.initial/100.);
        if(d.store==EngineVolume)world::setInt(d.address)=22281;
        if(d.store==EngineInt)world::setInt(d.address)=d.initial;
    }
    auto& v=settingsView;
    beginView(Screen::Settings);
    check(v.draft[Brightness]==100 && v.draft[ReadSpeed]==350,"Original real-valued options");
    for(int n=0;n<Sections;++n){
        v.collect(n);show("settings-"+num(n));
        for(size_t i=0;i<v.rows.size();i++){
            int k=v.rows[i];
            if(k<OptionCount)check(!v.draft.format(k).empty(),"Setting label "+num(k));
        }
    }
    v.collect(Controls);
    check(v.draft.bindings.find(DIK_1)==Slot1 && v.draft.bindings.find(Ctrl+DIK_1)==Skill1,"Modern profile");
    v.nudge(Scheme,1);
    check(v.draft.bindings.find(DIK_1)==Skill1 && v.draft.bindings.find(DIK_S)==Skills,"Original profile");
    v.resetSection();
    v.moveFocus(8);show("controls");
    v.nudge(OptionCount+Bag,1);press(DIK_P);
    check(v.capture==Bag && !ui.status.empty() && v.draft.bindings.get(Bag)==DIK_I,"Reject duplicate");
    show("binding-conflict");
    press(DIK_B,true,false,true);
    check(!v.capture && v.draft[Scheme]==2 && v.draft.bindings.find(Ctrl+Alt+DIK_B)==Bag,"New chord");
    check(v.draft.bindings.get(Expand)==DIK_J,"Keep other custom bindings");
    v.nudge(OptionCount+Bag,1);press(DIK_BACK);
    check(v.draft.bindings.get(Bag)==0,"Allow unbind");
    v.collect(Saves);v.nudge(Period,8);v.nudge(QuickMax,20);
    check(v.draft[Period]==23 && v.draft[QuickMax]==15,"Independent limits");
    v.resetSection();check(v.draft[Period]==15 && v.draft[Scheme]==2,"Reset this section only");
    press(DIK_ESCAPE);
    check(preview::tapped==DIK_ESCAPE && !v.accepted && !world::getInt(FO_VAR_changed),"Cancel has no side effects");
    beginView(Screen::Settings,800,600);v.collect(Display);v.moveFocus(15);
    show("settings-compact");
    beginView(Screen::Settings,1280,720);v.collect(Sounds);v.slide(Music,9999);v.nudge(Voice,-5);
    check(v.draft[Music]==100 && v.draft[Voice]==43,"Slider range");
    // Native preferences use test-owned variables. The runner never targets a
    // live game configuration or changes system audio.
    v.apply();
    check(v.accepted && world::getInt(FO_VAR_changed)==1 && world::getInt(0x663990)==32767 &&
        world::getInt(0x663980)==22281 && preview::tapped==DIK_RETURN,"Only touched audio variables changed");
    settings.defaults();settings.apply();ui=Panel{};current=nullptr;
}
}
