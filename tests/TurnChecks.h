// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace scene {
using namespace refit;
void fieldBackdrop(int shiftX=0,int shiftY=0){
    auto* src=lookup(sceneId());
    Canvas bg;bg.reset(src->width,src->height,15);
    auto draw=[&](MapPatch m){
        auto& f=sprites.get(m.fid,m.dir,m.frame);
        bg.patch(f,{0,0,f.width,f.height},{m.x+shiftX,m.y+shiftY,m.w,m.h},true);
    };
    for(auto& q:fieldGround)draw(q);
    for(auto& q:townForChecks.objects)draw(q);
    bg.scaleTo(src->surface,src->width,src->height);
}
void placeActor(Obj* actor){
    auto* src=lookup(sceneId());
    Rect rect=actorRect(actor);auto& frame=actorFrame(actor);
    if(frame.width==0 || frame.height==0)return;
    for(int y=0;y<rect.h;++y)for(int x=0;x<rect.w;++x){
        auto index=frame.data[y*frame.height/rect.h*frame.width+x*frame.width/rect.w];
        if(index && unsigned(rect.y+y)<unsigned(src->height) && unsigned(rect.x+x)<unsigned(src->width))
            src->surface[(rect.y+y)*src->width+rect.x+x]=index;
    }
}
void dumpField(const char* name){
    auto* src=lookup(sceneId());long pitch=src->width;
    auto* pixels=fieldPixels(src->wID,src->surface,pitch,0,0,src->width,src->height);
    Canvas bg;bg.reset(screenW(),screenH());
    for(int y=0;y<src->height;++y)std::memcpy(bg.px.data()+y*bg.w,pixels+y*pitch,src->width);
    for(int i=1;i<int(world::num_windows);++i){
        auto* w=world::window[i];
        if(!w || w==src || (w->flags&fo::WinFlags::Hidden))continue;
        for(int y=0;y<w->height;++y)for(int x=0;x<w->width;++x){
            Byte color=w->surface[x+w->width*y];
            if(color || !(w->flags&fo::WinFlags::Transparent))bg.pixel(w->wRect.left+x,w->wRect.top+y,color);
        }
    }
    preview::dump(name,bg.px,bg.w,bg.h);
}
void tacticsChecks(){
    settings.defaults();settings.apply();
    // The character-sheet fixture deliberately grants Awareness. Begin
    // both field passes with identical, unperked perception.
    auto previousAwareness=preview::ranks[fo::PERK_bonus_awareness];
    preview::ranks[fo::PERK_bonus_awareness]=0;preview::awareness=false;
    enterField();
    fieldBackdrop(-108,-52);
    hero->tile=20100;friend1->tile=20504;
    logbook={};logbook.add(tr("Сулик подходит ближе.","Sulik moves closer."));logbook.add(tr("Вы видите вывеску заведения.","You see a sign."));
    placeActor(hero);placeActor(friend1);
    std::array<int,10> bound{};
    for(int i=0;i<10;++i){bound[i]=assignment(hero,i);assign(hero,i,0);}
    assign(hero,0,-2);assign(hero,6,-5);
    deck.pane.changed=true;deck.update(true);dumpField("field-compact");
    auto savedHP=hero->critter.health;
    hero->critter.health=4;
    auto savedLog=logbook;
    for(int n=0;n<5;++n)logbook.add(tr("Вам не удалось вскрыть замок на двери.","You fail to pick the lock on the door."),sand);
    auto* door=object((2<<24)|222,(2<<24)|4,tr("Дверь","Door"));
    auto& proto=preview::proto[door->protoId].scenery;
    proto.type=fo::ScenerySubType::DOOR;
    auto* previous=world::objectTable[20096];
    preview::locate(door,20096);preview::shut=true;
    objectsMenu.start(deck.pane,{ObjectRef(door)},912,320);
    deck.pane.changed=true;deck.update(true);
    check(deck.pane.exists(Dock::Menu) && !deck.pane.exists(Dock::Belt) &&
        std::any_of(objectsMenu.actions.begin(),objectsMenu.actions.end(),[](auto& a){return a.code==Interaction::Lock;}),
        "The same lock icon appears in place of the quick belt in a locked door menu");
    dumpField("field-door");
    logbook=savedLog;
    objectsMenu.clear(deck.pane);
    hero->critter.health=savedHP;world::objectTable[20096]=previous;preview::shut=false;
    for(int i=0;i<10;++i)assign(hero,i,bound[i]);
    deck.pane.changed=true;deck.update(true);dumpField("field-explore");
    tapAt(Dock::Belt,{Verb::BeltLatch});dumpField("field-folded");
    tapAt(Dock::Belt,{Verb::BeltLatch});
    auto* enemy=personAt(610,5,tr("Бандит","Raider"),34);
    auto* hidden=personAt(611,14,"Не виден",18);
    hero->tile=20100;friend1->tile=20504;
    enemy->tile=20095;hidden->tile=20493;
    enemy->critter.teamNum=hidden->critter.teamNum=1;
    hidden->flags=fo::ObjectFlag::Hidden;
    hero->critter.movePoints=6;world::combat_free_move=2;
    preview::flags=sfall::COMBAT|sfall::PCOMBAT;
    Obj* line[]={friend1,hero,enemy,hidden};
    world::combat_list=line;world::combat_turn_obj=hero;world::list_total=world::list_com=4;
    auto& stripe=tactics.order;
    stripe.collect();
    check(stripe.entries.size()==3 && stripe.entries[0].done && stripe.selected==1,"Combat order filters hidden enemies");
    auto row=stripe.entries[2];check(row.detail().find(tr("ОЗ","HP"))==Str::npos,"No metagame information");
    preview::awareness=true;check(row.detail().find(tr("ОЗ","HP"))!=Str::npos,"Awareness perk");preview::awareness=false;
    check(expense(4,4).left==4 && expense(4,4).attack && !expense(5,4).attack,"Movement before an attack");
    hero->critter.damageFlags=4;
    check(expense(2,1).left==0 && !expense(3,1).reachable,"Crippled leg changes AP threshold");
    hero->critter.damageFlags=0;hero->critter.movePoints=0;
    check(!letTurnFinish(true),"Keep bonus movement");
    world::combat_free_move=0;
    check(letTurnFinish(true),"Finish with no AP");
    settings.value[AutoEnd]=0;check(!letTurnFinish(true) && letTurnFinish(false),"Manual or original end");
    settings.value[AutoEnd]=1;preview::noCost=true;
    check(!letTurnFinish(true),"Zero-cost attack keeps the turn");preview::noCost=false;
    hero->critter.movePoints=6;world::combat_free_move=2;
    int tile=game::tile_num_in_direction(hero->tile,0,4);
    auto pos=mapCell(tile);
    preview::mx=pos.x;preview::my=pos.y;
    world::gmouse_3d_current_mode=0;
    logbook={};logbook.add(tr("Начинается бой.","Combat begins."),amber);logbook.add(tr("Сулик попадает по цели.","Sulik hits the target."));
    logbook.add(tr("Бандит получает 11 ед. урона.","Raider takes 11 points of damage."),red);
    preview::obstacles[20101]=hidden;
    heldKeys[DIK_V]=true;deck.pane.changed=true;
    deck.update(true);
    check(tactics.range.path.size()==4 && deck.board.moveExtra==2 && deck.board.moveCost==2,"Hover preview reaches correct cell");
    check(!tactics.range.reach.empty() && std::none_of(tactics.range.reach.begin(),tactics.range.reach.end(),
        [](auto& s){return s.tile==20101;}),"No reach through obstacle");
    for(int i=0;i<3;++i)placeActor(line[i]);
    enemy->critter.health-=11;deck.pane.changed=true;deck.update(true);
    check(tactics.numbers.recent.size()==1 && tactics.numbers.recent.front().amount==11,"Actual loss, not rolled damage");
    dumpField("field-combat");
    heldKeys[DIK_V]=false;
    deck.pane.changed=true;deck.update(true);
    dumpField("field-path");
    check(tactics.numbers.update(nowMs()+2000)==false,"Floating damage expires");
    check(FiringLine::nearTrajectory({100,100},{290,100},{180,100},10,8,false) &&
        !FiringLine::nearTrajectory({100,100},{290,100},{180,160},10,8,true),"Ally on and off line");
    preview::radius=3;friend1->tile=enemy->tile+1;
    check(tactics.reticle.unsafe(hero,enemy,handItem(hero,1),2),"Ally inside explosion radius");
    preview::radius=0;friend1->tile=20101;
    tapAt(Dock::Turns,{Verb::Turn,enemy->id});
    check(preview::focused==enemy->tile,"Center on initiative");
    world::combat_list=nullptr;world::list_com=world::list_total=0;
    world::partyMemberCount=1;
    deck.pane.changed=true;deck.update(true);
    check(!deck.pane.exists(Dock::Turns) && !deck.pane.exists(Dock::Crew),
        "Do not cover the map with two extra portraits of a lone player");
    world::partyMemberCount=2;
    world::combat_free_move=0;world::combat_turn_obj=nullptr;preview::flags=0;
    preview::obstacles.clear();
    leaveField();
    preview::ranks[fo::PERK_bonus_awareness]=previousAwareness;
}
}
