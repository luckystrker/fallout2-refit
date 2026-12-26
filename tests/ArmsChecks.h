// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace scene {
using namespace refit;
void gunTests(){
    enabled=true;preview::flags=0;ui=Panel{};world::inven_dude=nullptr;
    hero->critter.movePoints=8;hero->critter.damageFlags=0;
    friend1->critter.damageFlags=0;friend1->critter.health=16;
    world::partyMemberCount=2;world::partyMemberList[0].object=hero;world::partyMemberList[1].object=friend1;
    hero->tile=20100;friend1->tile=20101;friend1->elevation=hero->elevation=0;world::map_elevation=0;
    preview::bags[hero].clear();preview::bags[friend1].clear();
    preview::sync(hero);preview::sync(friend1);
    auto* first=item(hero,9,4,weapon,"10-мм пистолет",3,200);
    auto* second=item(hero,9,4,weapon,"10-мм пистолет",3,200);
    auto* gun=item(friend1,10,2,weapon,"Пистолет-пулемет",4,400);
    preview::worn[hero][1]=first;preview::worn[hero][2]=second;
    preview::worn[friend1][1]=gun;preview::worn[friend1][2]=nullptr;
    item(hero,29,30,ammo,"10-мм бронебойные",1,30);
    item(hero,36,31,ammo,"10-мм экспансивные",1,55);
    item(friend1,36,31,ammo,"10-мм экспансивные",1,55);
    first->item.charges=second->item.charges=gun->item.charges=0;
    check(ammoChoice(first,cartridges(hero,first))==-1,"Ambiguous ammunition");
    rememberAmmo(first,29);rememberAmmo(second,36);
    check(rememberedAmmo(first)==29 && rememberedAmmo(second)==36,"Two matching guns remember different rounds");
    check(refillTeam()==3,"Both hands and companion reload from separate bags");
    check(first->item.ammoPid==29 && second->item.ammoPid==36 && gun->item.ammoPid==36,"No preference leak");
    check(first->item.charges==12 && gun->item.charges==24 && roundsOf(hero,36)==12 && !roundsOf(friend1,36),"No shared rounds");
    check(!refillTeam(),"No duplicate reload");
    first->item.charges=7;
    check(!loadGun(hero,1,36,false) && first->item.charges==7,"Cannot mix cartridges");
    auto& hand=world::itemButtonItems[1];
    hand.item=first;hand.flags=256;hand.mode=1;hand.primaryAttack=2;hand.secondaryAttack=3;
    auto& left=world::itemButtonItems[0];
    left.item=second;left.flags=256;left.mode=2;left.primaryAttack=0;left.secondaryAttack=1;
    Arm arm;arm.read(1);check(arm.modes.size()==3 && arm.modes[1].cost==6 && arm.select(2),"Primary, aimed, reload");
    preview::flags=sfall::COMBAT|sfall::PCOMBAT;
    hero->critter.movePoints=1;
    check(!loadGun(hero,1,29,false) && first->item.charges==7,"No reload without AP");
    hero->critter.movePoints=8;
    check(loadGun(hero,1,29,false) && ap()==6,"One reload cost");
    assign(hero,1,40);item(hero,40,29,drug,"Стимулятор",0,175,3);
    int health=hero->critter.health;
    check(useQuick(1) && hero->critter.health==health+4 && ap()==3 && quantityOf(hero,40)==2,"One dose and adjusted inventory cost");
    preview::movingHero=true;
    auto lines=logbook.entries.size();
    check(!useQuick(1) && ap()==3 && quantityOf(hero,40)==2 && field.queue.empty() &&
          logbook.entries.size()==lines+1 && logbook.entries.front().tone==amber,"Busy actors give feedback and never defer a dose");
    preview::movingHero=false;
    preview::denyUse=true;check(!useQuick(1) && ap()==3 && quantityOf(hero,40)==2 &&
        logbook.entries.size()==lines+2 && logbook.entries.front().tone==amber,"Rejected use is free and explained");
    preview::denyUse=false;hero->critter.movePoints=2;
    check(!useQuick(1) && ap()==2 && quantityOf(hero,40)==2,"Insufficient action points");
    friend1->tile=20105;hero->critter.movePoints=5;
    check(medicineReach(friend1)==Reach::Distant && !useQuick(1,false,friend1) && quantityOf(hero,40)==2,"Out-of-range party target");
    friend1->elevation=1;
    check(medicineReach(hero)==Reach::Ready && medicineReach(friend1)==Reach::Blocked &&
        !useQuick(1,false,friend1) && quantityOf(hero,40)==2 && ap()==5,"An inaccessible portrait never consumes a dose");
    friend1->elevation=0;
    check(!refillTeam(),"Never reload automatically during combat");
    hero->critter.movePoints=8;friend1->tile=20101;
    preview::flags=0;enabled=false;
}
}
