// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace scene {
using namespace refit;
void sampleTalk(DialogChoice* options){
    auto& t=conversation;
    t.armed=true;t.ally=false;t.barter=true;
    t.speaker=tr("Торговец","Trader");
    t.backdrop=game::win_add(0,0,640,480,black,0);
    t.controls=game::win_add(0,290,640,190,black,0);
    t.reply=game::win_add(135,225,379,58,black,0);
    t.choices=game::win_add(131,335,388,112,black,0);
    Canvas frame;frame.reset(640,480,15);
    auto patch=[&](MapPatch m){
        auto& f=sprites.get(m.fid,m.dir,m.frame);
        frame.patch(f,{0,0,f.width,f.height},{m.x-116,m.y-214,m.w,m.h},true);
    };
    for(auto& q:fieldGround)patch(q);
    for(auto& q:townForChecks.objects)patch(q);
    frame.fit(hero->artFid,{262,51,80,125});
    frame.fit(friend1->artFid,{313,46,80,123});
    frame.decal(103,0,0);
    frame.scaleTo(lookup(t.backdrop)->surface,640,480);
    const char* answers[]={
        tr("1. Кто здесь снаряжает караваны?","1. Who runs the caravans here?"),
        tr("\x95 Покажи, что у тебя есть на продажу.","\x95 Let me see what you have for sale."),
        tr("Я слышал, что за перевалом пропадают люди. Знаешь об этом что-нибудь?",
           "I heard people have gone missing beyond the pass. Know anything about it?"),
        tr("Мне пора. Увидимся.","Time to go. See you around.")};
    for(int i=0;i<30;i++){
        strcpy_s(options[i].text,i<4?answers[i]:tr("Расскажи об этом поподробнее.","Tell me a little more about that."));
        options[i].reaction=49+i%3;
    }
    t.stage(tr("До ближайшего караванного двора полдня пути. Если собираешься выходить на закате, возьми фонарь. В камнях легко пропустить поворот.",
        "It's half a day to the nearest caravan stop. Take a lantern if you leave at sundown. It's easy to miss the turn among those rocks."),options,4,false);
}
void dialogue(){
    settings.defaults();settings.apply();
    enabled=true;preview::flags=sfall::DIALOG;
    world::num_windows=1;game::allowWindows=true;
    auto& t=conversation;
    DialogChoice options[30]{};
    sampleTalk(options);
    check(t.available() && mode()==Screen::Talk,"Active reply loop");
    check(t.answers[0].text[0]!='1' && t.answers[1].text[0]!=' ' && t.answers[0].tone==green,"Do not duplicate numbering or reveal hidden checks");
    beginView(Screen::Talk);show("talk");
    check(t.memory.empty(),"Reading a line does not add a choice");
    press(DIK_ESCAPE);press(DIK_0);check(t.pending==-1,"Cannot bypass the dialogue");
    choose({Verb::Select,2});check(t.pending==2 && !t.confirm(3),"Reject stale response count");
    check(t.confirm(4) && t.memory.size()==1,"Record committed lines");
    Str longText;
    for(int i=0;i<6;++i)longText+=t.words+" ";
    t.stage(longText,options,30,true);
    t.ally=true;t.speaker=tr("Сулик","Sulik");
    check(t.answers[0].tone==soft && t.answers[2].tone==red,"Empathy follows native reaction");
    settings.value[SpeechScale]=4;
    beginView(Screen::Talk,800,480);
    check(t.speech.end()>0 && t.shown>0,"Long speech and answer scrolling");
    show("talk-small");
    press(DIK_NEXT);check(t.speech.top>0 && t.first==0,"Independent scrolling");
    for(int n=0;n<29;++n){
        press(DIK_DOWN);
        check(t.choice==n+1 && t.offsets[n+1]>=t.first && t.offsets[n+1]<t.first+t.page,"Keyboard choice remains visible");
    }
    show("talk-bottom");
    choose({Verb::History});show("talk-history");
    press(DIK_1);check(t.pending==-1,"No blind choices under review");
    press(DIK_ESCAPE);check(!t.record && t.choice==29,"Return to the same option");
    show("talk-end");choose({Verb::Select,29});
    check(t.pending==29 && t.confirm(30),"Extended choice");
    t.stage(tr("Уже уходишь?","Leaving already?"),options,1,false);
    t.arrange();press(DIK_B);check(t.pending==Conversation::Trade && t.memory.size()==2,"Trade is not an answer");
    t.pending=-1;t.barter=false;press(DIK_B);check(t.pending==-1,"Respect barter flag");
    int ids[]={t.choices,t.reply,t.controls,t.backdrop};
    ui.reveal();
    for(int id:ids)game::win_delete(id);
    current=nullptr;ui=Panel{};clearConversation();
    check(t.memory.empty() && !t.armed,"No history after conversation");
    game::allowWindows=false;enabled=false;preview::flags=0;settings.defaults();settings.apply();
}
}
