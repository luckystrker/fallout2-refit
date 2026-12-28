// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
// Drive the real mode changes, dispatch queue and frame loop against memory
// only. No window handles, game process, DirectInput device or OS events.
namespace scene {
using namespace refit;
void pollMode(DWORD m){
    preview::flags=m;
    changeMode(m);
    frame();
}
bool button(int code){
    bool down=refit::key(code,true);
    check(refit::key(code,false)==down,"Dispatch key release to the same owner");
    return down;
}
void pointAt(Act act){
    auto& s=ui.surface;
    for(auto& a:ui.areas)if(a.action==act && a.enabled){
        preview::mx=s.rect.x+(a.box.cx()*s.rect.w+s.raster.w/2)/s.raster.w;
        preview::my=s.rect.y+(a.box.cy()*s.rect.h+s.raster.h/2)/s.raster.h;
        return;
    }
    throw std::runtime_error("Missing live action "+statsPair(int(act.v),act.n));
}
int sourceWindow(int w=320,int h=240){
    return int(game::win_add(42,47,w,h,black,fo::WinFlags::Exclusive));
}
bool hiddenWindow(int id){
    return lookup(id) && (lookup(id)->flags&fo::WinFlags::Hidden);
}
void dialogueReturn(bool nativeFallback,bool hidden,bool barter=false){
    if(hidden)deck.command(HideHud);
    frame();
    int bar=deck.pane[Dock::Bar].surface.id;
    pollMode(sfall::DIALOG);
    check(deck.dialogueBar && deck.frozen && !deck.live && hiddenWindow(world::interfaceWindow),
          "No stock HUD while the dialogue opens");
    DialogChoice options[30]{};
    sampleTalk(options);
    auto& t=conversation;
    t.actor=trader->id;
    int ids[]={t.backdrop,t.controls,t.reply,t.choices};
    frame();
    check(active() && current==&t && deck.pane[Dock::Bar].areas.empty(),"Dialogue owns input instead of the passive dashboard");
    for(int id:ids)check(hiddenWindow(id),"Stock conversation is hidden");
    if(nativeFallback){
        button(DIK_F8);frame();
        check(!current && t.skip && !hiddenWindow(t.controls) && !hiddenWindow(t.choices),"F8 still hands the dialogue back to the game");
    }else if(barter){
        button(DIK_B);frame();
        check(t.pending==Conversation::Trade,"Barter selected from dialogue");
        resumeDialogue();
        check(!current && !hiddenWindow(t.controls),"Explicit handoff to barter restores native controls");
        pollMode(sfall::DIALOG|sfall::SPECIAL);
        world::i_wid=sourceWindow();world::target_stack[0]=trader;
        pollMode(sfall::DIALOG|sfall::BARTER);
        check(current==&bagView && deck.dialogueBar && hiddenWindow(world::interfaceWindow),"Barter retains the passive strip");
        game::win_delete(world::i_wid);pollMode(sfall::DIALOG);
        t.armed=true;t.pending=Conversation::Waiting;frame();
        check(current==&t && active(),"Replies resume after barter");
    }
    if(!nativeFallback){
        game::win_show(t.controls);
        finishReplies();
        check(!current && !ui.surface.ready() && !backdrop.shade.ready(),"Release the dialogue without a stale overlay");
        for(int id:ids)check(hiddenWindow(id),"Do not show legacy answers during exit animation");
    }
    game::win_show(world::interfaceWindow);
    pollMode(sfall::SPECIAL|(hidden?sfall::COMBAT:0));
    check(!deck.live && deck.frozen && deck.dialogueBar && hiddenWindow(world::interfaceWindow),
          "sfall drops DIALOG before the stock panel slides away");
    for(auto id:ids)game::win_delete(id);
    pollMode(0);
    check(deck.live && !deck.frozen && !deck.dialogueBar && hiddenWindow(world::interfaceWindow) &&
          deck.pane[Dock::Bar].surface.id==bar && deck.pane.exists(Dock::Bar)!=hidden,
          "Return to the same dashboard once, respecting H");
    if(hidden){deck.command(HideHud);frame();}
    game::win_show(world::interfaceWindow);frame();
    check(hiddenWindow(world::interfaceWindow) && !deck.pane[Dock::Bar].areas.empty(),
          "Re-hide a late stock HUD even between dashboard paints");
}
void flows(){
    setup();settings.defaults();settings.apply();session.reset();
    preview::flags=0;world::map_elevation=0;
    world::game_user_wants_to_quit=world::loadingGame=0;
    hero->tile=20100;friend1->tile=20503;
    enterField();
    int px=5*screenW()/4,py=5*screenH()/4;
    check(FieldPointer::convert(px,py,5*screenW()/2,5*screenH()/2) && px==screenW()/2 && py==screenH()/2,
          "Map window pixels to the native resolution");
    px=-1;check(!FieldPointer::convert(px,py,screenW(),screenH()),"Ignore outside the game");
    FieldPointer pointer;pointer.windowed=true;
    pointer.observe(12,10,13,10);pointer.observe(90,18,90,16);
    check(pointer.absolute(),"Require aligned windowed cursors for same-frame button presses");
    pointer.observe(400,200,99,99);
    check(!pointer.absolute(),"Fall back when the game uses relative mouse motion");
    pointer.reset();
    pointer.observe(90,100,90,100,10);
    pointer.observe(90,100,90,100,11);
    for(int i=0;i<7;++i)pointer.observe(90,100,520,304,15+i);
    check(!pointer.absolute() && pointer.reliable(90,100,22),"Same poll jump to HUD uses client near last stable sample");
    check(!pointer.reliable(145,120,23) && !pointer.reliable(90,100,123),"A diverging or stale pointer falls back to GNW");
    pointer.reset();check(!pointer.reliable(90,100,32),"No previous window pointer after focus loss");
    check(refit::key(DIK_W,true) && refit::key(DIK_M,true) && quickMap.held,"Held camera and quick map");
    check(refit::key(DIK_I,true) && !field.queue.empty(),"Pending shortcut");
    camera.captureMiddle(4,3,true);
    aimAt(Dock::Bar,{Verb::Trigger,Bag});mouse(0,true);
    check(deck.pane.left && camera.held,"Unreleased field gestures");
    windowActivation(false);
    check(!gameFocused && !heldKeys[DIK_W] && field.queue.empty() && !deck.pane.left &&
        !camera.held && !quickMap.held && !worldInputAllowed(),"Switch away cancels all held input");
    windowActivation(true);frame();
    mouse(0,false);check(fieldInput(-1)==-1,"No delayed inventory after focus returns");
    deck.command(HideHud);frame();
    check(deck.live && deck.hidden && !deck.pane.exists(Dock::Bar) && hiddenWindow(world::interfaceWindow),
          "Hide both dashboards");
    int overMap=sourceWindow();
    frame();frame();
    check(deck.frozen && !deck.live && !deck.pane.exists(Dock::Bar) && hiddenWindow(world::interfaceWindow),
          "A native prompt must not resurrect the old dashboard when H is active");
    game::win_delete(overMap);frame();
    check(deck.live && deck.hidden && !deck.frozen && hiddenWindow(world::interfaceWindow),
          "Hidden map mode survives a cancelled native prompt");
    pollMode(sfall::SAVEGAME);frame();
    check(deck.frozen && !deck.pane.exists(Dock::Bar) && hiddenWindow(world::interfaceWindow),
          "A quicksave without the UI must keep both dashboards hidden");
    pollMode(0);deck.command(HideHud);frame();
    check(deck.live && !deck.hidden && deck.pane.exists(Dock::Bar) && hiddenWindow(world::interfaceWindow),
          "The next H restores the new dashboard once");
    int beforeSave=deck.pane[Dock::Bar].surface.id;
    settings.value[WorldScale]=5;
    frame();
    check(lens.live && lens.transform.zoom==200 && lens.pan(67,39),"Pan a magnified map before confirmation");
    auto parkedView=lens.transform;
    Point local{320,160};
    auto source=parkedView.world(local);
    auto* mapWindow=lookup(sceneId());
    auto* pixel=mapWindow->surface+local.y*mapWindow->width+local.x;
    auto* enlarged=mapWindow->surface+source.y*mapWindow->width+source.x;
    *pixel=18;*enlarged=87;
    lens.marks.px[local.y*lens.marks.w+local.x]=44;lens.painted=true;
    int nativeConfirm=sourceWindow();
    frame();frame();
    check(deck.frozen && !deck.live && hiddenWindow(world::interfaceWindow) &&
          deck.pane[Dock::Bar].surface.id==beforeSave && deck.pane[Dock::Bar].areas.empty() && !deck.captured(),
          "The native prompt retains the panel without accepting field input");
    long pitch=mapWindow->width;
    auto* visible=fieldPixels(sceneId(),pixel,pitch,local.x,local.y,1,1);
    check(lens.passive && !lens.live && !mapZoomActive() && !camera.wheel(-1) &&
          mapMouse(local.x,local.y).x==local.x && *visible==87 && pitch==1,
          "Native prompts retain the zoomed map without field input or overlays");
    game::win_delete(nativeConfirm);frame();
    check(lens.live && !lens.passive && lens.transform.zoom==200 && lens.transform.cropX==parkedView.cropX &&
          lens.transform.cropY==parkedView.cropY && mapMouse(local.x,local.y).x==source.x,
          "Cancelling restores exactly the same crop and cursor mapping");
    check(!deck.frozen && deck.live && !deck.pane[Dock::Bar].areas.empty() &&
          deck.pane[Dock::Bar].surface.id==beforeSave,"Restore live input after cancel");
    preview::flags=sfall::COMBAT|sfall::PCOMBAT;
    aimView=AimView{};aimView.native=sourceWindow(504,309);aimView.target=friend1;aimView.captured=255;
    tactics.numbers.seen[friend1->id]={int(friend1->tile),43};
    deck.leave(true);aimView.open=true;startScreen(Screen::Aim);frame();
    check(current==&aimView && deck.frozen && !deck.live && hiddenWindow(world::interfaceWindow) &&
          deck.pane[Dock::Bar].surface.id==beforeSave && deck.pane[Dock::Bar].areas.empty(),
          "Passive instruments remain below the aiming window");
    button(DIK_5);frame();
    check(aimView.result==4 && ui.lock,"Aimed strike queued in the native poll");
    aimView.open=false;detach(false);
    check(deck.frozen && hiddenWindow(world::interfaceWindow) && tactics.numbers.seen.count(friend1->id),
        "Do not flash the old HUD or lose pre-hit health during the strike");
    game::win_delete(aimView.native);aimView=AimView{};
    frame();check(deck.live && !deck.frozen && deck.pane[Dock::Bar].surface.id==beforeSave,
        "Restore the same strip after the strike");
    pollMode(0);
    preview::flags=sfall::SAVEGAME;changeMode(preview::flags);
    check(!deck.live && !lens.live && deck.frozen && hiddenWindow(world::interfaceWindow) &&
        deck.pane[Dock::Bar].areas.empty() && !deck.pane.exists(Dock::Crew),
        "Only the passive dashboard remains during an immediate save");
    frame();
    check(deck.frozen && deck.pane[Dock::Bar].surface.id==beforeSave && !deck.captured(),"Input poll during the save");
    pollMode(0);
    check(deck.live && !deck.frozen && hiddenWindow(world::interfaceWindow) &&
        deck.pane[Dock::Bar].surface.id==beforeSave && !deck.pane[Dock::Bar].areas.empty(),
        "Reactivate the same field strip once after a quick save");
    pollMode(sfall::SAVEGAME);pollMode(sfall::LOADGAME);
    check(!lens.passive && !lens.live && lens.windowId==-1,"Loading never borrows the previous zoom or map");
    settings.value[WorldScale]=0;
    check(!deck.frozen && !deck.pane.exists(Dock::Bar) && !hiddenWindow(world::interfaceWindow),
        "A load fully releases the previous field");
    pollMode(0);
    guide.open=true;pollMode(sfall::HELP);
    check(current==&guide && !deck.live && active(),"Help loop replaces the field");
    check(button(DIK_7),"Choose skill bindings in help");
    frame();show("guide-skills");
    check(guide.topic==GuideView::Expertise && guide.entries.at(1).key=="Ctrl+1","Actual skill bindings in help");
    button(DIK_3);frame();show("guide-items");
    check(guide.topic==GuideView::Objects,"Inventory gestures in help");
    button(DIK_TAB);frame();show("guide-combat");
    button(DIK_F1);frame();check(guide.finished && ui.lock,"Repeat help shortcut to exit");
    guide.open=false;detach(false);pollMode(0);check(deck.live && !ui.lock,"Leave help");
    check(button(DIK_F8) && deck.off && !hiddenWindow(world::interfaceWindow),"Field fallback");
    frame();check(!deck.live && !button(DIK_I),"Field fallback passes native commands");
    check(button(DIK_F8) && !deck.off,"Enable dashboard");
    frame();check(deck.live && hiddenWindow(world::interfaceWindow),"Reattach field");
    dialogueReturn(false,false);
    dialogueReturn(false,false,true);
    dialogueReturn(false,true);
    dialogueReturn(true,false);
    check(refit::key(DIK_I,true) && fieldInput(-1)=='i',"Field command to stock inventory");
    world::i_wid=sourceWindow();
    pollMode(sfall::INVENTORY);
    check(refit::key(DIK_I,false) && current==&bagView && !deck.live && active() &&
        hiddenWindow(world::i_wid) && !hiddenWindow(ui.surface.id),"Single visible inventory, release owned by field");
    check(backdrop.shade.ready() && !hiddenWindow(backdrop.shade.id) && !backdrop.instruments.px.empty() &&
          int(world::window_index[backdrop.shade.id])<int(world::window_index[ui.surface.id]),
          "Only frozen Refit controls are visible behind a modal");
    int left=-1,right=-1;
    for(auto& a:ui.areas)if(a.action.v==Verb::Gear){
        if(a.action.n==2)left=a.box.x;
        if(a.action.n==1)right=a.box.x;
    }
    check(left>=0 && right>left,"Hands match field positions");
    bag.hand=2;
    pointAt({Verb::Gear,1});mouse(0,true);mouse(0,false);frame();
    check(bag.hand==1 && bag.equip==1,"Inspect the actual equipped hand");
    pointAt({Verb::Select,0});mouse(0,true);frame();pointAt({Verb::Gear,1});frame();
    check(ui.dragging && heldMouse[0],"Drag an item");
    refit::key(DIK_LSHIFT,true);windowActivation(false);windowActivation(true);mouse(0,false);frame();
    check(!ui.dragging && !shift() && !heldMouse[0] && ui.downButton==-1 && active() &&
        gear(hero,1)->protoId==8,"Switching applications cancels inventory drops");
    pointAt({Verb::ScrollTrack,listRows,0});mouse(0,true);frame();
    int start=bag.list[0].start;preview::my=ui.surface.rect.bottom()-5;frame();
    check(bag.list[0].start==3 && bag.list[0].start>start && ui.dragging,"Grab and scrub to the last page");
    mouse(0,false);frame();check(!ui.dragging && bag.list[0].start==3,"Release thumb over footer without activating it");
    pointAt({Verb::ScrollTrack,listRows,0});check(wheel(120),"Scroll rail accepts the wheel");frame();
    check(bag.list[0].start==2,"Wheel stays in the correct list");
    check(!refit::key(DIK_LCONTROL,true) && button(DIK_F) && !refit::key(DIK_LCONTROL,false),"Chord inside screen");
    button(DIK_C);button(DIK_N);button(DIK_B);frame();
    check(bag.edit==0 && bag.list[0].rows.size()==1 && bag.selected().it==med && !ui.lock,"Type, filter and intercept screen shortcuts in a single poll");
    button(DIK_ESCAPE);frame();
    check(bag.edit<0 && active(),"First escape only leaves search");
    pointAt({Verb::Select,0});mouse(1,true);mouse(1,false);frame();
    check(bag.popup && captureMouse(),"Button pair to context menu");
    button(DIK_ESCAPE);frame();check(!bag.popup && active(),"Close just the item menu");
    int modal=sourceWindow();frame();
    check(!active() && !button(DIK_ESCAPE),"Original modal owns its escape");
    game::win_delete(modal);frame();
    check(active() && !ui.lock,"Resume after native prompt");
    button(DIK_F8);frame();
    check(current==nullptr && bypass && !hiddenWindow(world::i_wid) && !captureMouse() && !backdrop.shade.ready(),"F8 shows original");
    frame();check(!current && !button(DIK_ESCAPE),"Keep fallback until inventory exits");
    game::win_delete(world::i_wid);
    pollMode(0);check(deck.live && !bypass,"Back on map");
    world::i_wid=sourceWindow();pollMode(sfall::INVENTORY);
    check(current==&bagView && bag.edit<0 && bag.list[0].query.empty(),"Reopen clean inventory");
    pointAt({Verb::Select,1});mouse(0,true);frame();
    check(ui.pressed==Act{Verb::Select,1},"Hold item");
    preview::tapped=0;button(DIK_P);frame();
    check(preview::tapped==DIK_ESCAPE && ui.lock && nextScreenKey==DIK_P && button(DIK_ESCAPE),"Do not leak a second escape");
    game::win_delete(world::i_wid);
    pollMode(0);
    check(fieldInput(-1)=='p' && !nextScreenKey && captureMouse(),"Deferred Pip-Boy and held click cannot select scenery");
    mouse(0,false);frame();check(!captureMouse(),"Release former screen's held click");
    backdrop.open(Screen::Map);
    check(backdrop.shade.ready() && !hiddenWindow(backdrop.shade.id) &&
          std::all_of(backdrop.shade.raster.px.begin(),backdrop.shade.raster.px.end(),[](Byte b){return b==black;}),
          "No old status bar on the world map");
    backdrop.shade.destroy();
    world::pip_win=sourceWindow(640,480);pollMode(sfall::PIPBOY);
    check(current==&pipView && active() && hiddenWindow(world::pip_win),"Switch to Pip-Boy");
    button(DIK_ESCAPE);frame();check(ui.lock,"Close Pip-Boy");
    game::win_delete(world::pip_win);pollMode(0);
    world::i_wid=sourceWindow();world::target_stack[0]=chest;
    world::target_curr_stack=world::curr_stack=0;pollMode(sfall::INTFACELOOT);
    check(current==&bagView && ui.kind==Screen::Loot && !bag.list[1].rows.empty(),"Open real loot controller");
    int src=ui.surface.id;game::win_delete(src);frame();
    check(!current && bypass && !hiddenWindow(world::i_wid),"Lost surface restores original");
    game::win_delete(world::i_wid);pollMode(0);
    // Use the same return paths that sit between get_input and the
    // original native loops. Modifiers must not rewrite a panel command.
    routedPause=routedTrade=routedOptions=routedMenu=routedArea=true;
    preview::tapped=0;
    world::i_wid=sourceWindow();world::target_stack[0]=trader;
    pollMode(sfall::DIALOG|sfall::BARTER);
    check(current==&bagView && ui.kind==Screen::Trade && active(),"Trading owns the nested dialog");
    refit::key(DIK_LSHIFT,true);button(DIK_ESCAPE);frame();
    check(ui.lock && !preview::tapped && nativeAction(Screen::Title,'x')=='x' &&
        barterInput()=='t' && nativeAction(Screen::Trade,111)==111,"Lowercase trade exit routed exactly once");
    refit::key(DIK_LSHIFT,false);
    game::win_delete(world::i_wid);pollMode(0);
    world::optnwin=sourceWindow();
    pollMode(sfall::ESCMENU);
    check(current==&pauseView && active(),"Pause");
    refit::key(DIK_LCONTROL,true);
    pointAt({Verb::Button,3});mouse(0,true);mouse(0,false);frame();
    check(ui.lock && !preview::tapped && nativeAction(Screen::Pause,16)=='p',"Open settings even with Ctrl held");
    int originalSettings=sourceWindow(640,480);
    world::setInt(FO_VAR_prfwin)=originalSettings;
    pollMode(sfall::ESCMENU|sfall::OPTIONS);
    check(current==&settingsView && active() && hiddenWindow(originalSettings),"Settings within pause");
    button(DIK_RETURN);frame();
    check(settingsView.accepted && ui.lock && !preview::tapped &&
        nativeAction(Screen::Settings,10)==13 && nativeAction(Screen::Settings,-1)==-1,"Ctrl+Enter applies preferences once");
    refit::key(DIK_LCONTROL,false);game::win_delete(originalSettings);world::setInt(FO_VAR_prfwin)=0;
    pollMode(sfall::ESCMENU);button(DIK_L);frame();
    check(nativeAction(Screen::Pause,-1)=='l' && ui.lock && !preview::tapped,"Load command from pause");
    pollMode(sfall::ESCMENU|sfall::LOADGAME);
    check(!current && !hiddenWindow(world::optnwin),"Restore native pause source");
    world::lsgwin=sourceWindow();saveView.prepare(false,0);
    frame();
    check(current==&saveView && active(),"Load selector");
    int before=preview::engineLoads;
    button(DIK_ESCAPE);frame();
    check(saveView.finished && !saveView.choice && preview::engineLoads==before,"Cancel before engine I/O");
    detach(false);saveView=SaveView{};game::win_delete(world::lsgwin);pollMode(sfall::ESCMENU);
    check(current==&pauseView && !ui.lock && !pauseView.sent,"Return to pause after cancel");
    button(DIK_E);button(DIK_Y);frame();
    check(pauseView.modal() && !pauseView.agree && !world::game_user_wants_to_quit && !ui.lock,
        "Queued events cannot confirm the menu");
    button(DIK_F8);frame();check(current==&pauseView && pauseView.modal(),"No fallback during confirmation");
    button(DIK_ESCAPE);frame();
    check(!pauseView.modal() && active() && !world::game_user_wants_to_quit,"Escape keeps pause open");
    button(DIK_E);frame();button(DIK_TAB);frame();button(DIK_RETURN);frame();
    check(ui.lock && world::game_user_wants_to_quit==2 && ui.reply==-1,
        "Confirm returns to the main menu through the existing game loop");
    world::game_user_wants_to_quit=0;
    game::win_delete(world::optnwin);pollMode(0);
    check(deck.live && !current && ui.events.empty(),"Back in field with no queued events");
    leaveField();
    enabled=true;game::allowWindows=true;preview::loaded=false;
    world::main_window=sourceWindow(640,480);
    world::setInt(0x519504)=0;
    prepareTitle();frame();
    check(titlePending && !active() && !ui.areas.empty() && hiddenWindow(world::main_window) &&
        ui.surface.ready() && !hiddenWindow(ui.surface.id),"Draw the new menu before the palette fades in");
    releaseTitle();
    check(!current && !titlePending,"Release menu even if the engine skips its input loop");
    game::win_show(world::main_window);prepareTitle();
    int firstMenu=ui.surface.id;
    world::setInt(0x519504)=1;pollMode(0);
    check(!titlePending && active() && ui.surface.id==firstMenu,"First input uses the prepainted menu");
    check(current==&titleView && hiddenWindow(world::main_window),"Main menu without loaded player");
    int opened=0;
    preview::titlePreferences=[&](long fromTitle){
        ++opened;
        check(fromTitle==1 && !current && !inFrame && !preview::tapped,"Direct preferences without HRP's language picker");
        int page=sourceWindow(640,480);
        world::setInt(FO_VAR_prfwin)=page;
        pollMode(sfall::OPTIONS);
        check(active() && current==&settingsView && hiddenWindow(page),"Title settings use the in-game controller");
        button(DIK_ESCAPE);frame();
        check(nativeAction(Screen::Settings,-1)==27,"Cancel settings through native path");
        pollMode(0);game::win_delete(page);world::setInt(FO_VAR_prfwin)=0;
        return 0L;
    };
    preview::tapped=0;button(DIK_O);frame();frame();
    check(opened==1 && current==&titleView && active() && hiddenWindow(world::main_window),
        "Return to the live title once without a second menu");
    preview::titlePreferences={};
    for(int n=0;n<3;++n){
        windowActivation(false);game::win_show(world::main_window);game::win_hide(ui.surface.id);
        windowActivation(true);frame();
        check(active() && hiddenWindow(world::main_window) && !hiddenWindow(ui.surface.id) && ui.hidden.size()==1,
            "A late HRP fade-in or focus return cannot cover the active menu");
    }
    refit::key(DIK_LMENU,true);
    pointAt({Verb::Button,1});mouse(0,true);mouse(0,false);frame();
    check(titleInput()=='n' && ui.lock && !preview::tapped,"Main menu never emits an Alt chord");
    refit::key(DIK_LMENU,false);titleView.sent=nowMs()-401;frame();
    check(active(),"Return to main menu after cancel");
    routedPause=routedTrade=routedOptions=routedMenu=routedArea=false;
    button(DIK_F8);frame();frame();
    check(!current && !hiddenWindow(world::main_window),"Keep original title after F8");
    world::setInt(0x519504)=0;frame();
    game::win_delete(world::main_window);world::main_window=0;
    preview::loaded=true;enabled=game::allowWindows=false;
    check(world::num_windows==1 && !bypass && !current,"No leaked UI surface");
}
}
