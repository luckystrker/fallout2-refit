// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace scene {
using namespace refit;
int worldIcon(int pid){
    auto& b=preview::files[-20000-pid];
    int fid=b.size()>12?int(preview::u32(&b[8])):-1;
    check(fid>=0 && preview::files.count(fid),"Local field item sprite "+std::to_string(pid));
    return fid;
}
void contextChecks(){
    auto backup=std::make_unique<fo::ObjectTable*[]>(40000);
    for(int i=0;i<40000;++i){backup[i]=world::objectTable[i];world::objectTable[i]=nullptr;}
    settings.defaults();settings.apply();
    preview::blockAt=-1;
    enterField();fieldBackdrop(-108,-52);
    hero->tile=20100;friend1->tile=20503;
    placeActor(hero);placeActor(friend1);
    auto add=[](int pid,int art,int kind,Str title,int t){
        auto* it=item(nullptr,pid,art,kind,title,1,1);
        it->artFid=worldIcon(pid);
        auto& raw=preview::files[-20000-pid];
        if(raw.size()>=128){
            auto fid=preview::u32(&raw[124]);
            if((fid>>24)==7 && preview::files.count(fid))preview::proto[pid].item.inventoryFid=fid;
        }
        preview::locate(it,t);placeActor(it);return it;
    };
    auto* pack=add(40,29,drug,"Стимулятор",20098);
    auto* spare=add(40,29,drug,"Стимулятор",20098);
    auto* pistol=add(9,4,weapon,"10-мм пистолет",20098);
    auto* vest=add(1,3,armor,"Кожаная броня",20298);
    auto* blade=add(4,8,weapon,"Нож",20498);
    auto* pile=add(41,20,misc,"Деньги",20498);pile->item.charges=153;
    auto* cache=add(42,5,container,"Ящик",19903);
    auto* unknown=add(29,30,ammo,"Патроны",19905);
    unknown->flags=fo::ObjectFlag::Hidden;
    auto& menu=objectsMenu;auto& glow=menu.labels;
    check(inspectable(cache),"Known container is initially visible");
    auto& inventoryArt=preview::proto[cache->protoId].item.inventoryFid;
    auto originalArt=inventoryArt;inventoryArt=-1;
    Canvas thumbnail;thumbnail.reset(38,27,0);
    stampObject(thumbnail,{0,0,38,27},cache,fieldKind(cache));
    check(&objectPicture(cache,fieldKind(cache))==&actorFrame(cache) &&
        std::count_if(thumbnail.px.begin(),thumbnail.px.end(),[](Byte px){return px!=0;})>20,
        "Furniture without inventory art has a visible map thumbnail");
    inventoryArt=originalArt;
    check(&objectPicture(pack,Kind::Loose)==&sprites.get(preview::proto[pack->protoId].item.inventoryFid),
        "Small portable supplies retain inventory-sized art");
    cache->flags=fo::ObjectFlag::NoHighlight;
    check(!inspectable(cache),"Undiscovered container with suppressed outline stays secret");
    cache->flags|=fo::ObjectFlag::Seen;
    unknown->flags=cache->flags;
    glow.scan();
    check(inspectable(cache) && !inspectable(unknown) &&
          std::any_of(glow.seen.begin(),glow.seen.end(),[&](const auto& row){
              return row.kind==Kind::Cache && row.ref.find()==cache;
          }),"Only a discovered container may override the native outline suppression");
    cache->flags|=fo::ObjectFlag::Hidden;
    check(!inspectable(cache),"Scripts can hide even a previously seen container");
    cache->flags=fo::ObjectFlag::NoHighlight|fo::ObjectFlag::Seen;
    unknown->flags=fo::ObjectFlag::Hidden;
    preview::roofOpaque=true;
    glow.scan();
    check(glow.seen.empty() && !inspectable(cache) && !onScreen(vest),"A closed roof hides labels and click targets");
    world::setInt(roofCutoutAddress)=long(hero);
    preview::roofHole=true;
    check(inspectable(cache),"Match the native cursor inside the transparent player cutout");
    world::setInt(roofCutoutAddress)=0;
    preview::roofHole=false;
    preview::roofOutside=true;preview::roofChecks=0;
    check(inspectable(cache) && !preview::roofChecks,"Out-of-map edges never call the unchecked roof sampler");
    preview::roofOpaque=preview::roofOutside=false;
    glow.scanned=0;
    HoldOrToggle shiftKey;shiftKey.press(100);shiftKey.release(200,2);
    check(shiftKey.on(2),"Short press sticks");
    shiftKey.press(280);shiftKey.release(900,2);check(shiftKey.on(2),"Hold restores prior on state");
    shiftKey.press(1100);shiftKey.release(1200,2);check(!shiftKey.on(2),"Short press toggles back off");
    shiftKey.press(1400);shiftKey.release(2000,0);check(!shiftKey.on(0),"Hold only");
    shiftKey.press(2400);shiftKey.cancelled=true;shiftKey.release(2500,2);check(!shiftKey.fixed,"Click modifier does not latch");
    noteSearched(cache);check(wasSearched(cache) && !wasSearched(vest),"Record searched container, not adjacent ground item");
    key(DIK_LSHIFT,true);key(DIK_LSHIFT,false);
    key(DIK_LMENU,true);deck.update(true);
    auto& labels=deck.pane[Dock::Labels].areas;
    check(labels.size()==5,"Loose labels collapse identical items and exclude hidden objects");
    bool counted=false,distinct=true;
    for(auto& a:labels){
        if(a.hint.find("x2")!=Str::npos)counted=true;
        for(auto& b:labels)if(&a!=&b && intersects(a.box,b.box))distinct=false;
    }
    check(counted && distinct,"Stack count and disjoint hit boxes");
    auto act=labels[0].action;
    aimAt(Dock::Labels,act);deck.pane.changed=true;deck.update(true);dumpField("field-labels");
    tapAt(Dock::Labels,act);check(preview::picked && preview::picked->id==act.n,"Native pickup targets the clicked label");
    tapAt(Dock::Labels,act,true);check(menu.open(),"Right click opens item menu");
    exportPanel("world-menu",deck.pane[Dock::Menu]);
    auto skill=std::find_if(menu.actions.begin(),menu.actions.end(),[](auto& opt){return opt.code==Interaction::Skills;});
    tapAt(Dock::Menu,{Verb::WorldAction,int(skill-menu.actions.begin())});
    exportPanel("world-skills",deck.pane[Dock::Menu]);
    tapAt(Dock::Menu,{Verb::WorldSkill,1});
    check(!menu.open() && preview::selectedSkill==skillIds[1],"Menu calls the real skill code");
    key(DIK_LMENU,false);
    auto area=actorRect(pack);
    int xx=-1,yy=-1;
    for(int y=area.y;y<area.bottom();++y)for(int x=area.x;x<area.right();++x)
        if(spriteHit(pack,x,y) && spriteHit(spare,x,y)){xx=x;yy=y;}
    check(xx!=-1,"Opaque overlap point");
    preview::mx=xx;preview::my=yy;deck.update(true);
    mouse(1,true);mouse(1,false);deck.update(true);
    check(menu.list.size()>=2,"Exact hit list under cursor");exportPanel("overlap",deck.pane[Dock::Menu]);
    auto ref=ObjectRef(pack);pack->flags|=fo::ObjectFlag::Hidden;
    check(!ref.find(),"Menu item stale before release");pack->flags=0;
    menu.clear(deck.pane);
    // Match one visible pixel instead of clicking the whole bounding box.
    auto single=actorRect(cache);
    int sx=-1,sy=-1;
    for(int y=single.y;sy==-1 && y<single.bottom();++y)
        for(int x=single.x;x<single.right();++x)
            if(spriteHit(cache,x,y) && glow.hits(x,y).size()==1){sx=x;sy=y;break;}
    check(sx>=0 && sy>=0,"Find an exposed container pixel");
    auto previousProfile=keys.profile;
    auto previousMode=world::gmouse_3d_current_mode;
    keys.profile=0;
    world::gmouse_3d_current_mode=0;
    preview::mx=sx;preview::my=sy;deck.update(true);
    check(deck.pane.hover==Dock::None && !alt(),"Movement cursor over a single object");
    mouse(1,true);mouse(1,false);deck.update(true);
    check(menu.target()==cache && menu.list.size()==1 && deck.pane.exists(Dock::Menu),
        "Modern exploration opens actions for one container on the first right-click");
    menu.clear(deck.pane);
    deck.pane.point(sx,sy);
    check(!menu.press(deck.pane,false),"Left click still walks");
    keys.profile=1;
    check(!menu.press(deck.pane,true) && !menu.open(),"Classic movement keeps native cursor cycling");
    heldKeys[DIK_LMENU]=true;
    check(menu.press(deck.pane,true) && menu.target()==cache,"Alt opens the classic movement cursor context");
    heldKeys[DIK_LMENU]=false;
    menu.clear(deck.pane);
    world::gmouse_3d_current_mode=1;
    check(menu.press(deck.pane,true) && menu.target()==cache,"Classic action cursor still opens the menu");
    menu.clear(deck.pane);
    keys.profile=2;
    world::gmouse_3d_current_mode=0;
    check(menu.press(deck.pane,true) && menu.target()==cache,"Custom bindings retain direct interaction");
    menu.clear(deck.pane);
    keys.profile=0;
    preview::flags=sfall::COMBAT|sfall::PCOMBAT;
    check(!menu.press(deck.pane,true) && !menu.open(),"Single combat target still cycles cursors");
    preview::flags=0;
    for(int m:{2,3}){
        world::gmouse_3d_current_mode=m;
        check(!menu.press(deck.pane,true) && !menu.open(),"Keep native attacks and targeting");
    }
    world::gmouse_3d_current_mode=0;
    auto was=cache->flags;cache->flags|=fo::ObjectFlag::Hidden;
    check(!menu.press(deck.pane,true) && !menu.open(),"Hidden container behaves like empty ground");
    cache->flags=was;
    deck.pane.point(screenW()/3,screenH()/3);
    check(glow.hits(deck.pane.x,deck.pane.y).empty() && !menu.press(deck.pane,true),
          "Right click on vacant ground still cycles the cursor");
    keys.profile=previousProfile;world::gmouse_3d_current_mode=previousMode;
    int max=preview::stats[hero][12];preview::stats[hero][12]=0;
    check(!interact(pistol,Interaction::Pick),"Reject overweight pickup");preview::stats[hero][12]=max;
    auto* door=object((2<<24)|222,(2<<24)|4,"Дверь");door->scriptId=-1;
    auto& d=preview::proto[door->protoId].scenery;d.type=fo::ScenerySubType::DOOR;d.scriptId=-1;
    preview::locate(door,19898);
    check(portalTest(door)==1,"Pass ordinary door");door->scriptId=850;
    check(portalTest(door)==0,"Respect scripted door");
    fo::ScriptListInfoItem scriptList[]={{"kivicdor",7},{"ZIMtlDor",10},{"ziwoddor",10},{"ZILckDor",8},{"Ziwoddor2",10}};
    auto previousScripts=world::scriptListInfo;auto scriptCount=world::maxScriptNum;
    world::scriptListInfo=scriptList;world::maxScriptNum=5;
    fo::ScriptInstance handler{};
    handler.id=door->scriptId=0x03000007;handler.selfObject=door;
    check(!portalTest(door),"Missing script instance is never treated as a generic door");
    preview::doorScript=&handler;
    check(!portalTest(door),"Vic's door stays manual even when unlocked");
    handler.scriptIdx=1;check(portalTest(door)==1,"RP generic metal door");
    handler.scriptIdx=2;check(portalTest(door)==1,"RP generic wooden door, independent of script ordering");
    preview::shut=true;check(!portalTest(door),"A generic handler cannot override a lock");preview::shut=false;
    preview::jammed=true;check(!portalTest(door),"A generic handler cannot override a jam");preview::jammed=false;
    d.door.keyCode=413;check(!portalTest(door),"Keyed doors require explicit use");d.door.keyCode=0;
    handler.selfObject=cache;check(!portalTest(door),"Reused script owner");handler.selfObject=door;
    handler.scriptIdx=3;check(!portalTest(door),"Generic locked door handler remains manual");
    handler.scriptIdx=4;check(!portalTest(door),"Do not match a script just by prefix");
    handler.scriptIdx=5;check(!portalTest(door),"Invalid script index");
    preview::doorScript=nullptr;door->scriptId=-1;
    world::scriptListInfo=previousScripts;world::maxScriptNum=scriptCount;
    preview::jammed=true;check(!portalTest(door),"No jammed door");preview::jammed=false;
    preview::flags=sfall::COMBAT|sfall::PCOMBAT;
    check(!portalTest(door),"Manual doors in combat");preview::flags=0;
    preview::shut=true;d.door.keyCode=303;
    auto* keycard=item(hero,448,22,keyItem,"Ключ",0,0);preview::proto[448].item.key.keyCode=305;
    check(!carriedKey(hero,door) && !portalTest(door),"Wrong key refused");
    preview::proto[448].item.key.keyCode=303;
    check(interact(door,Interaction::Open) && preview::usedKey==keycard,"Correct key delegated to the original game");
    preview::shut=false;
    friend1->tile=20099;preview::obstacles[friend1->tile]=friend1;
    trail.note(friend1->tile);preview::orderTile=-1;
    check(trail.tryClear() && preview::orderTile>=0 && preview::orderTile!=hero->tile,"Move a blocking ally aside");
    preview::obstacles.clear();trail.asked-=670;trail.tick(0);
    check(preview::orderTile==friend1->tile && !trail.waiting,"Continue only after clearing the way");
    friend1->tile=20112;preview::camp=true;preview::orderTile=-1;
    trail.after=20102;trail.follow(nowMs(),0);check(preview::orderTile<0,"Stay order overrides automatic following");
    preview::camp=false;trail.after=20102;trail.check=0;trail.follow(nowMs(),0);
    check(preview::orderTile>=0,"Separated member catches up on foot");
    friend1->tile=20101;
    glow.outline.fixed=false;leaveField();
    for(int i=0;i<40000;i++)world::objectTable[i]=backup[i];
}
}
