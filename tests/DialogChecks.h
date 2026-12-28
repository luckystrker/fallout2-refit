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
void conversationTactics(DialogChoice* options){
    auto& t=conversation;
    auto* old=world::partyMemberList;int members=world::partyMemberCount;
    auto* actor=personAt(817,12,tr("Сулик","Sulik"),85);
    preview::stats[actor][7]=85;
    fo::ObjectListData team[2]{};
    team[0].object=hero;team[1].object=actor;
    world::partyMemberList=team;world::partyMemberCount=2;
    world::dialog_target=actor;world::dialog_target_is_party=1;
    t.actor=actor->id;t.ally=true;t.barter=true;t.speaker=nameOf(actor);
    preview::preferredWeapon=item(actor,922,5,weapon,tr("Кувалда","Sledgehammer"),12,120);
    preview::preferredArmor=item(actor,923,1,armor,tr("Кожаная куртка","Leather Jacket"),5,250);
    preview::disposition=3;
    t.stage(tr("В путь?","Ready?"),options,2,false);
    beginView(Screen::Talk);show("talk-ally");
    choose({Verb::Order});press(DIK_1);
    check(t.modal() && t.tactics.active && t.pending<0 && preview::disposition==3,
          "Tactics is an in-dialogue page, not a scripted choice");
    t.tactics.apply(t.actor,{Verb::Disposition,4});
    t.tactics.apply(t.actor,{Verb::Tactic,5});
    check(t.tactics.setting<0 && preview::disposition==3,"Unsupported preset disabled and presets are read only");
    press(DIK_W);press(DIK_A);
    check(gear(actor,1)==preview::preferredWeapon && gear(actor,0)==preview::preferredArmor,
        "Equip the speaker, not the player");
    ui.status.clear();show("talk-tactics");
    choose({Verb::Disposition,0});show("talk-custom");
    check(preview::disposition==0,"Opt into the companion's own custom packet");
    preview::lockedSetting=2;preview::lockedValue=0;
    for(int n=0;n<CompanionTactics::count;++n){
        int selected=rules[n].count-1;
        auto before=rules[n].value(actor);
        t.tactics.apply(t.actor,{Verb::Tactic,n});show("talk-rule-"+num(n));
        t.tactics.apply(t.actor,{Verb::TacticValue,rules[n].count,n});
        t.tactics.apply(t.actor,{Verb::TacticValue,0,(n+1)%CompanionTactics::count});
        if(n==2)t.tactics.apply(t.actor,{Verb::TacticValue,0,n});
        check(rules[n].value(actor)==before && t.tactics.setting==n,"Reject unavailable or stale preference");
        choose({Verb::TacticValue,selected,n});
        check(t.tactics.setting==-1 && rules[n].value(actor)==selected,"Set this rule by its native index");
        preview::tactics[n]=before;
    }
    preview::lockedSetting=preview::lockedValue=-1;
    press(DIK_ESCAPE);check(!t.tactics.active && t.choice==0 && t.pending<0,"Exit without advancing dialogue");
    press(DIK_T);press(DIK_TAB);press(DIK_RETURN);
    check(t.tactics.setting==0,"Keyboard navigation for tactics");
    press(DIK_ESCAPE);check(t.tactics.active && t.tactics.setting==-1,"Back one level");
    beginView(Screen::Talk,800,480);show("talk-tactics-small");
    press(DIK_B);check(t.pending==Conversation::Trade,"Exchange stays available in tactics");
    t.pending=Conversation::Waiting;
    world::dialog_target=hero;t.tactics.apply(t.actor,{Verb::Disposition,1});
    check(preview::disposition==0,"Reject a speaker change in the middle of the command");
    t.tactics={};world::dialog_target=nullptr;world::dialog_target_is_party=0;
    world::partyMemberList=old;world::partyMemberCount=members;
    preview::preferredArmor=preview::preferredWeapon=nullptr;preview::disposition=2;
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
    {
        Font other(103);
        beginView(Screen::Talk);
        check(game::text_curr()==103,"Measuring a scripted reply restores its previous font");
    }
    check(t.textScale()==200 && t.wordsBox().w>=500,"Double the original pixels and use spare width");
    auto lines=t.speech.lines.size();auto offsets=t.offsets;
    t.arrange();
    check(int(t.speech.lines.size())==int(lines) && offsets==t.offsets,"A script font cannot change dialogue wrapping");
    show("talk");
    check(t.memory.empty(),"Reading a line does not add a choice");
    for(int i=1;i<=optionDefs[SpeechScale].high;++i){
        settings.value[SpeechScale]=i;
        check(settings.format(SpeechScale)==num(t.textScale())+"%","Dialogue size labels match existing preference values");
    }
    settings.value[SpeechScale]=0;
    check(textPercent==100,"Dialogue type size does not leak to the rest of the interface");
    press(DIK_ESCAPE);press(DIK_0);check(t.pending==-1,"Cannot bypass the dialogue");
    choose({Verb::Select,2});check(t.pending==2 && !t.confirm(3),"Reject stale response count");
    check(t.confirm(4) && t.memory.size()==1,"Record committed lines");
    Str longText;
    for(int i=0;i<6;++i)longText+=t.words+" ";
    t.stage(longText,options,30,true);
    t.ally=true;t.speaker=tr("Сулик","Sulik");
    check(t.answers[0].tone==soft && t.answers[2].tone==red,"Empathy follows native reaction");
    settings.value[SpeechScale]=6;
    beginView(Screen::Talk,800,480);
    {
        TextSize scale(t.textScale());
        check(widthOf("[30]")<=t.gutter()-9 && t.gutter()<t.optionsBox().w,"Room for two-digit choice numbers");
        for(auto& line:t.speech.lines)check(widthOf(line.text)<=t.wordsBox().w,"Speech fits without shrinking");
        for(auto& line:t.review.lines)check(widthOf(line.text)<=t.optionsBox().w-t.gutter(),"Reply fits without shrinking");
    }
    check(t.speech.end()>0 && t.shown>0,"Long speech and answer scrolling");
    check(t.page>=6 && t.speech.rows>=6,"Room for six lines in each pane even on the smallest window");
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
    conversationTactics(options);
    int ids[]={t.choices,t.reply,t.controls,t.backdrop};
    ui.reveal();
    for(int id:ids)game::win_delete(id);
    current=nullptr;ui=Panel{};clearConversation();
    check(t.memory.empty() && !t.armed,"No history after conversation");
    game::allowWindows=false;enabled=false;preview::flags=0;settings.defaults();settings.apply();
}
}
