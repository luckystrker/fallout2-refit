// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace scene {
using namespace refit;
void loadPartyTemplate(int pid){
    auto& raw=preview::files[-pid];
    constexpr auto size=offsetof(fo::Proto,critter)+offsetof(fo::Proto::Critter,skills)+18*4;
    check(raw.size()>=size,"Local party template "+std::to_string(pid));
    auto& data=preview::proto[pid];
    for(size_t offset=0;offset<size;offset+=4){
        auto value=preview::u32(&raw[offset]);std::memcpy((BYTE*)&data+offset,&value,4);
    }
}
void squad(){
    static fo::ObjectListData actors[6]{};
    auto* another=personAt(161,32,"Маркус",68);
    another->tile=20102;another->elevation=0;
    friend1->protoId=static_cast<fo::ProtoID>(16777313);
    world::partyMemberList=actors;
    actors[0].object=hero;actors[1].object=friend1;actors[2].object=another;
    world::partyMemberCount=3;
    preview::stats[another][7]=78;preview::stats[another][12]=240;
    auto plan=growth.plan(friend1);
    check(plan.valid() && growth.plan(another).minLevel==12,"Sulik and Marcus from local party.txt");
    for(int pid:{16777313,16777377,16777376}){
        auto& f=sprites.get(faceArt(pid));
        check(f.width>90 && f.height>90,"Installed neutral portrait");
        for(Rect r:{Rect{0,0,31,41},Rect{0,0,58,79},Rect{0,0,25,27}}){
            auto roi=headCrop(faceArt(pid)&4095,f,r.w,r.h);
            check(roi.x>=0 && roi.right()<=f.width && roi.bottom()<=f.height,"Head inside frame");
            auto thumbnail=reduceFace(f,roi,r.w,r.h);
            int lit=0;
            for(Byte i:thumbnail.data){
                if(i>228)throw std::runtime_error("Portrait uses animated colors");
                if(i)++lit;
            }
            check(lit>r.w*r.h/3,"Visible face in all portrait sizes");
        }
    }
    check(faceArt(hero->protoId)==-1 && faceArt(16999999)==-1,"No substitute face for other characters");
    int idx=int(friend1->protoId);
    loadPartyTemplate(idx);loadPartyTemplate(int(another->protoId));
    friend1->artFid=preview::proto[idx].fid;another->artFid=preview::proto[another->protoId].fid;
    for(int pid:plan.steps)loadPartyTemplate(pid);
    auto hpBefore=preview::proto[idx].critter.base.health;
    auto first=growth.deltas(friend1,plan,0);
    check(!first.empty() && preview::proto[idx].critter.base.health==hpBefore,"Show delta without changing companion stats");
    friend1->critter.poison=5;another->critter.damageFlags=fo::DamageFlag::DAM_CRIP_ARM_RIGHT;
    item(friend1,40,29,drug,"Стимулятор",0,175,2);
    enterField();
    exportPanel("crew",deck.pane[Dock::Crew]);
    check(tapAt(Dock::Crew,{Verb::Portrait,friend1->id})=='i' && inventoryMember==friend1->id,"Open selected inventory");
    tapAt(Dock::Crew,{Verb::Portrait,friend1->id},true);
    check(deck.crew.member==friend1->id,"Open member card");
    deck.pane.hover=Dock::Crew;deck.pane.tip="Crew";deck.pane.hoverAt=nowMs()-2000;
    deck.pane.hint();
    check(!deck.pane.tooltip.ready(),"Portrait hint stays clear of the open companion card");
    deck.pane.tip.clear();
    exportPanel("sulik",deck.pane[Dock::Member]);
    check(std::none_of(deck.pane[Dock::Member].areas.begin(),deck.pane[Dock::Member].areas.end(),
        [](auto& area){return area.action==Act{Verb::Details,1};}),"Reduced profile has no forecast tab");
    showGrowth=true;deck.pane.changed=true;deck.update(true);
    tapAt(Dock::Member,{Verb::Details,1});exportPanel("growth",deck.pane[Dock::Member]);
    tapAt(Dock::Member,{Verb::Details,2});exportPanel("behavior",deck.pane[Dock::Member]);
    tapAt(Dock::Member,{Verb::Disposition,4});check(preview::disposition==2,"Unsupported preset disabled");
    tapAt(Dock::Member,{Verb::Disposition,3});check(preview::disposition==3,"Native supported preset applied");
    tapAt(Dock::Member,{Verb::Cancel});tapAt(Dock::Crew,{Verb::TeamMenu});
    exportPanel("orders",deck.pane[Dock::Orders]);
    auto hp=friend1->critter.health;
    tapAt(Dock::Orders,{Verb::TeamOrder,HealTeam});
    check(friend1->critter.health==hp+4 && quantityOf(friend1,40)==1,"Spend ordinary stimpak from companion");
    assign(hero,8,40);
    int count=quantityOf(hero,40);
    tapAt(Dock::Belt,{Verb::HotSlot,8},true);
    check(field.targetSlot==8 && companionHint(another).find(reachNotice(Reach::Distant))!=Str::npos,
          "Distant target gives the same reason on the portrait and in the log");
    aimAt(Dock::Belt,{Verb::HotSlot,8});deck.pane.hoverAt=nowMs()-2000;deck.pane.hint();
    check(deck.pane.tooltip.ready() && deck.pane.tooltip.rect.right()<deck.pane.box(Dock::Belt).x,
          "A multiline slot hint never hides another button");
    aimAt(Dock::Belt,{Verb::HotSlot,8});mouse(0,true);
    aimAt(Dock::Crew,{Verb::Portrait,friend1->id});mouse(0,false);fieldInput(-1);deck.update(true);
    check(field.targetSlot<0 && friend1->critter.health==hp+8 && quantityOf(hero,40)==count-1,"Drop medicine onto nearby party portrait");
    preview::orderTile=-1;
    check(partyCommand(Spread)>0 && preview::orderTile>=0,"Group uses reachable destinations");
    check(keys.find(DIK_R)==Reload && keys.find(Ctrl+DIK_R)==Gather &&
        keys.find(DIK_F)==Fight && keys.find(Ctrl+DIK_F)==HealTeam,"Separate Party Orders chords");
    auto team=formation();
    world::obj_dude=friend1;preview::flags=sfall::COMBAT|sfall::PCOMBAT;
    deck.update(true);
    check(formation()==team && !partyCommand(Gather),"No reshuffle or order while controlling companion");
    check(tapAt(Dock::Crew,{Verb::Portrait,hero->id})=='i' && inventoryMember==hero->id &&
        player()==friend1,"Inspect hero, keep control of companion");
    exportPanel("crew-turn",deck.pane[Dock::Crew]);
    world::obj_dude=hero;preview::flags=0;
    friend1->critter.poison=0;world::partyMemberCount=2;
    leaveField();inventoryMember=-1;showGrowth=false;
}
}
