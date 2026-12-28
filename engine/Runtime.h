// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace refit {
bool enabled=false;
bool titlePending=false;
bool inFrame=false;
bool bypass=false;
unsigned nextScreenKey=0;
DWORD requestedAt=0,closeAt=0;
View* viewFor(Screen k) {
    if(k==Screen::Guide)return &guide;
    if(k==Screen::UseOn)return &useOn;
    if(k==Screen::Record)return &recordView;
    if(k==Screen::Talk)return &conversation;
    if(k==Screen::Aim)return &aimView;
    if(k==Screen::Inventory || k==Screen::Loot || k==Screen::Trade)return &bagView;
    if(k==Screen::Journal)return &pipView;
    if(k==Screen::Area)return &localView;
    if(k==Screen::Map)return &worldView;
    if(k==Screen::Saves)return &saveView;
    if(k==Screen::Skills)return &skillView;
    if(k==Screen::Title)return &titleView;
    if(k==Screen::Settings)return &settingsView;
    if(k==Screen::Pause)return &pauseView;
    return nullptr;
}
bool otherWindow(){
    if(sfall::GetLoopFlags() & (sfall::COUNTERWIN|sfall::SPECIAL))return true;
    if(!ui.surface.ready())return false;
    int index=world::window_index[ui.surface.id];
    for(int n=index+1;n<int(world::num_windows) && n<50;++n){
        auto* w=world::window[n];
        if(w && !(w->flags&fo::WinFlags::Hidden) && (w->flags&fo::WinFlags::Exclusive))return true;
    }
    return false;
}
bool MenuView::otherModal()const{return otherWindow();}
bool active() { return enabled && ui.kind!=Screen::None && !ui.lock && !otherWindow(); }
// A press owned by a panel can outlive the panel (Escape while dragging).
// Keep the game's original mouse handler from seeing that press on the map.
bool heldMouse[2]={},swallowed[256]={};
void cancelGesture(){
    ui.events.clear();ui.pressed=ui.previous={};
    ui.downButton=-1;ui.lastClick=0;ui.dragging=false;ui.dirty=true;
}
void resetInput(){
    // Pure state reset: never destroy an engine window inside the window proc.
    // Changing applications must not commit a pending drag, shot or key binding.
    fieldPointer.reset();
    std::fill_n(heldKeys,256,false);
    std::fill_n(swallowed,256,false);
    heldMouse[0]=heldMouse[1]=false;
    cancelGesture();
    settingsView.waitingMod=0;
    auto& p=deck.pane;
    p.press={};p.capture=Dock::None;
    p.left=p.right=p.moved=deck.swallow=false;p.changed=true;
    for(auto& window:p.windows)window.pressed={};
    deck.pending.clear();field.queue.clear();field.targetSlot=-1;
    camera.resetPan();
    objectsMenu.labels.outline.suspend();
    quickMap.held=false;trail.abort();
    nextScreenKey=0;
}
void windowActivation(bool focused){
    gameFocused=focused;
    if(!focused && enabled)resetInput();
    if(focused && current)ui.dirty=true;
}
bool captureMouse() {return active() || heldMouse[0] || heldMouse[1] || deck.captured();}
bool checkpointBlocked(){
    // The world can still be technically active underneath a prompt, an
    // order card or an unfinished gesture. Wait for an ordinary field tick.
    return !gameFocused || inFrame || bypass || current || nextScreenKey || captureMouse() || blockedByGame() ||
        world::mouse_buttons || world::gmouse_3d_current_mode>1 || field.pendingRefill ||
        camera.held || quickMap.held || deck.busy || !deck.pending.empty() || !field.queue.empty() ||
        field.targetSlot!=-1 || field.ammoMenu!=-1 || objectsMenu.open() || deck.board.modesOpen ||
        deck.board.tools || deck.crew.member!=-1 || deck.crew.commandsOpen || logbook.expanded;
}
void enqueue(int type,int code) {
    long x=0,y=0;
    game::mouse_get_position(&x,&y);
    auto& win=ui.surface;
    if (ui.events.size()<80)
        ui.events.push_back({type,code,win.localX(x),win.localY(y),ctrl(),shift(),alt()});
}
bool wheel(int delta) {
    if(!gameFocused)return false;
    if (!active()) return deck.wheel(delta);
    enqueue(3,delta>0?-1:1);
    return true;
}
bool key(unsigned scanCode,bool down) {
    if (!enabled || !gameFocused || scanCode>=256) return false;
    heldKeys[scanCode]=down;
    if(deck.live && !deck.off && !active()){
        objectsMenu.labels.key(scanCode,down);
        deck.pane.changed=true;
    }
    // A native key-down can open one of our screens before the key-up arrives.
    // Return each release to the same side that received its corresponding press.
    if (!down) {
        if (scanCode==quickMap.key)quickMap.held=false;
        bool ours=swallowed[scanCode];
        swallowed[scanCode]=false;
        return ours;
    }
    swallowed[scanCode]=false;
    if (!active()) {
        if (ui.lock && !pipView.waiting && !otherWindow() && !modifier(scanCode) && !(alt() && scanCode==DIK_F4))
            return swallowed[scanCode]=true;
        return swallowed[scanCode]=deck.press(scanCode);
    }
    if (active() && current==&settingsView && settingsView.capture && !(alt() && scanCode==DIK_F4)){
        swallowed[scanCode]=true;enqueue(0,scanCode);return true;
    }
    if (scanCode==DIK_LCONTROL || scanCode==DIK_RCONTROL || scanCode==DIK_LSHIFT ||
        scanCode==DIK_RSHIFT || scanCode==DIK_LMENU || scanCode==DIK_RMENU ||
        (scanCode==DIK_F4 && alt())) return false;
    swallowed[scanCode]=true;
    enqueue(0,scanCode);
    return true;
}
void mouse(unsigned button,bool down) {
    if (!enabled || !gameFocused || button>=2)return;
    if (active()) {
        if (down || heldMouse[button])enqueue(down?1:2,button);
        heldMouse[button]=down;
    } else {
        if(!down && heldMouse[button] && !(button?deck.pane.right:deck.pane.left)){
            // The owner (panel, turn or dashboard) closed while down. This
            // release must not start pathfinding or reach an original window.
            heldMouse[button]=false;deck.swallow=true;return;
        }
        deck.mouse(button,down);
        heldMouse[button]=down && (button?deck.pane.right:deck.pane.left);
    }
}

void detach(bool restore) {
    if (ui.kind==Screen::None) return;
    ui.lock=true;
    bool reveal=restore || (current && current->restoreOnExit());
    titlePending=false;
    if(current)current->leave();
    current=nullptr;closeAt=0;
    ui.surface.destroy();
    backdrop.shade.destroy();
    if(reveal)ui.reveal();
    trace("close "+num(int(ui.kind)));
    ui=Panel{};
    sprites.prune();
}
Screen mode() {
    if(aimView.open)return Screen::Aim;
    if(saveView.picking)return Screen::Saves;
    auto m=sfall::GetLoopFlags();
    if ((m&sfall::CHARSCREEN) && recordView.armed)return Screen::Record;
    if ((m&sfall::HELP) && guide.open)return Screen::Guide;
    if (m&sfall::SKILLDEX)return Screen::Skills;
    if (m&sfall::AUTOMAP)return Screen::Area;
    if (m&sfall::PIPBOY) return Screen::Journal;
    if ((m&sfall::INTFACEUSE) && useOn.armed)return Screen::UseOn;
    if (m&sfall::BARTER) return Screen::Trade;
    if ((m&sfall::DIALOG) && conversation.armed && !(m&(sfall::DIALOGVIEW|sfall::SPECIAL)))return Screen::Talk;
    if (m&sfall::INTFACELOOT) return Screen::Loot;
    if ((m&sfall::INVENTORY) && !(m&(sfall::INTFACEUSE|sfall::INTFACELOOT|sfall::BARTER))) return Screen::Inventory;
    if (m&sfall::WORLDMAP) return Screen::Map;
    if (m&sfall::OPTIONS)return Screen::Settings;
    if (m&(sfall::SAVEGAME|sfall::LOADGAME))return Screen::None;
    if ((m&sfall::ESCMENU) && sfall::IsGameLoaded())return Screen::Pause;
    if (atMainMenu())return Screen::Title;
    return Screen::None;
}
void changeMode(DWORD state) {
    if (!enabled) return;
    if(!(sfall::GetLoopFlags()&sfall::DIALOG) && (conversation.armed || conversation.skip || conversation.actor!=-1))clearConversation();
    if(!(sfall::GetLoopFlags()&sfall::CHARSCREEN))recordView.armed=recordView.skip=false;
    if(!(sfall::GetLoopFlags()&sfall::INTFACEUSE))useOn.armed=useOn.skip=false;
    auto k=mode();
    if (k==Screen::None) bypass=false;
    if (ui.kind!=Screen::None && k!=ui.kind) detach(false);
    // Release the map even if the engine changes modes between input polls.
    // During a field save, keep the unclickable instrument strip in view.
    auto flags=sfall::GetLoopFlags()&~(sfall::COMBAT|sfall::PCOMBAT);
    if (k!=Screen::None || flags) {
        if(deck.live || deck.original!=-1){
            if(deck.keepDialogueBar(flags)){
                if(!deck.frozen)deck.leave(true);
                deck.dialogueBar=deck.frozen;
                if(deck.dialogueBar)deck.hideOriginal();
            }else deck.leave((flags==sfall::SAVEGAME && k==Screen::None) || k==Screen::Aim);
        }
        quickMap.held=false;quickMap.hide();
    }
}
void startScreen(Screen k) {
    if (k==Screen::None || (k!=Screen::Saves && k!=Screen::Title && k!=Screen::Settings && !player()) || screenW()<800 || screenH()<480) return;
    if(deck.frozen && !deck.dialogueBar && k!=Screen::Aim)deck.leave();
    auto* view=viewFor(k);
    if(!view)return;
    ui.kind=k;
    ui.english=gameEnglish;
    if(!view->available()){ui.kind=Screen::None;return;}
    auto r=view->layout();
    auto target=view->placement(r);
    int flags=fo::WinFlags::MoveOnTop|(view->exclusive()?fo::WinFlags::Exclusive:0);
    if(!deck.off)backdrop.open(k);
    if (!ui.surface.create(r.w,r.h,target,flags)) {
        backdrop.shade.destroy();ui.kind=Screen::None;bypass=true;return;
    }
    current=view;
    int from=view->source();
    if(from>0){
        ui.hide(from);
        // A return from Refit preferences can reuse the still-hidden title
        // window. Remember it so F8 can always bring the original menu back.
        if(k==Screen::Title && ui.hidden.empty() && lookup(from))ui.hidden.push_back({from,lookup(from)});
    }
    ui.background.reset(r.w,r.h);
    view->init();
    if (k==Screen::Trade && trading())survey.rememberService(contact(),Shop);
    if (k==Screen::Loot)noteSearched(contact());
    ui.dirty=true;
    trace("open "+num(int(k))+" "+statsPair(target.w,target.h)+" src="+num(from)+" view="+num(ui.surface.id));
}
void fallback() {
    if(deck.frozen && current==&aimView)deck.leave();
    if(current==&useOn){useOn.armed=false;useOn.skip=true;}
    if(current==&recordView){recordView.armed=false;recordView.skip=true;}
    if(current==&conversation){conversation.armed=false;conversation.skip=true;}
    bypass=true;
    detach(true);
}
void closeScreen() {
    ui.lock=true;
    closeAt=nowMs();
    if(current)current->close();else sfall::TapKey(DIK_ESCAPE);
}
void fieldAfterClose(unsigned scan) {
    if (inFight() && (scan==DIK_P || scan==DIK_Z)) {ui.message(tr("Недоступно во время боя","Unavailable in combat"));return;}
    nextScreenKey=scan;requestedAt=nowMs();
    closeScreen();
}
void paint() {
    if (ui.kind==Screen::None || !ui.surface.ready()) return;
    Font font;
    ui.areas.clear();
    canvas()=ui.background;
    if (!current)return;
    current->draw();
    if (current && current->showHints()) ui.tooltip();
    ui.surface.show();
    if (diagnostics && current==&bagView && player()) {
        static Str last;
        auto z=bag.selected();
        auto marker="bag rows="+statsPair(int(bag.list[0].rows.size()),int(bag.list[1].rows.size()))+" index="+num(bag.focus)+" pid="+num(z.pid)+
            " search="+num(bag.edit)+" hands="+statsPair(gear(bag.who(),1)?gear(bag.who(),1)->protoId:0,gear(bag.who(),2)?gear(bag.who(),2)->protoId:0)+
            " kg="+num(burden(bag.who()))+" HP="+num(bag.who()->critter.health)+" modal="+statsPair(bag.popup,bag.quantity);
        if (marker!=last) {trace(marker);last=marker;}
    }
    ui.lastDraw=nowMs();
    ui.dirty=false;
}
void prepareTitle(){
    if(!enabled || bypass || inFrame || current || sfall::IsGameLoaded() || sfall::GetLoopFlags() ||
       !titleView.available())return;
    inFrame=true;
    startScreen(Screen::Title);
    if(current==&titleView){
        titlePending=ui.lock=true;
        paint();
        if(diagnostics)trace("title ready before fade");
    }
    inFrame=false;
}
void releaseTitle(){
    if(current==&titleView)detach(false);
}
bool onTrack(Act a){return a.v==Verb::ScrollTrack || a.v==Verb::Rail;}
void moveTrack(int y,bool initial=false){
    if(ui.downButton>0)return;
    if(ui.pressed.v==Verb::ScrollTrack){
        scrubStock(y,initial);
        if(current==&useOn)useOn.info=0;
        return;
    }
    if(ui.pressed.v!=Verb::Rail || !current)return;
    for(auto& area:ui.areas)if(area.action==ui.pressed){
        int pos=trackPosition(area.box,y,area.first,area.action.n,area.last,initial);
        current->seek(area.action.pane,pos);
        ui.dirty=true;
        break;
    }
}
void hover(int x,int y) {
    auto hot=ui.hit(x,y);
    if (ui.mx==x && ui.my==y && hot.action==ui.over && hot.hint==ui.tip)return;
    ui.mx=x; ui.my=y;
    if (ui.pressed.v!=Verb::None && std::abs(ui.downX-x)+std::abs(ui.downY-y)>5) ui.dragging=true;
    if (hot.action!=ui.over || hot.hint!=ui.tip) {
        ui.over=hot.action;
        ui.tip=hot.hint;
        if(current)current->hover(hot.action);
        ui.lastHover=nowMs();
        ui.dirty=true;
    }
    if (ui.dragging) {
        if(onTrack(ui.pressed))moveTrack(y);
        ui.dirty=true;
    }
}
void process(Event e) {
    if(!current)return;
    if (!e.type) {
        ui.previous={};ui.lastClick=0;
        // Decide after any earlier event in this frame has opened a text or
        // quantity field. A key binding still captures the physical scan code.
        if(current!=&settingsView || !settingsView.capture){
            bool numbers=current->editing() || (current==&bagView && (bag.quantity || offer.amount));
            if(e.code==DIK_NUMPADENTER)e.code=DIK_RETURN;
            else if(numbers)e.code=keypadDigit(e.code);
            else if(e.code==DIK_NUMPAD7 && keys.find(DIK_NUMPAD7)==NoCommand)e.code=DIK_HOME;
            else if(e.code==DIK_NUMPAD8)e.code=DIK_UP;
            else if(e.code==DIK_NUMPAD2)e.code=DIK_DOWN;
            else if(e.code==DIK_NUMPAD6)e.code=DIK_RIGHT;
            else if(e.code==DIK_NUMPAD4)e.code=DIK_LEFT;
        }
        if (e.code==DIK_F8 && !current->editing() && !current->modal()) {fallback();return;}
        if(!screenCommand(e))current->key(e);
        ui.dirty=true;
        return;
    }
    // sfall reports buttons before the engine applies this frame's mouse delta.
    // Use the engine coordinates once that move is visible.
    long x=0,y=0; game::mouse_get_position(&x,&y);
    e.x=ui.surface.localX(x); e.y=ui.surface.localY(y);
    hover(e.x,e.y);
    auto target=ui.hit(e.x,e.y);
    if (e.type==3) {
        ui.previous={};ui.lastClick=0;
        current->scroll(target.action,e.code);
    } else if (e.type==1) {
        if(ui.downButton>=0 && ui.downButton!=e.code)return;
        ui.downButton=e.code;ui.downX=e.x;ui.downY=e.y;
        ui.pressed=target.enabled?target.action:Act{};ui.dragging=false;
        if(onTrack(ui.pressed) && !e.code)moveTrack(e.y,true);
    } else {
        if(ui.downButton!=e.code)return;
        ui.downButton=-1;
        Act a=target.action;
        bool plain=!e.code && !e.ctrl && !e.alt && !e.shift && !ui.dragging && a==ui.pressed &&
            a.v!=Verb::None && target.enabled && !onTrack(a);
        bool twice=plain && ui.previous==a && ui.lastClick && nowMs()-ui.lastClick<370;
        if(onTrack(ui.pressed)){if(!e.code)moveTrack(e.y);}
        else if (ui.dragging && !e.code) {
            current->drag(ui.pressed,a,e);
        }
        else if (a==ui.pressed && target.enabled) {
            if (a.v==Verb::Close) closeScreen();
            else current->click(a,e,twice);
        } else if (!target.enabled && !target.hint.empty()) ui.message(target.hint);
        ui.lastClick=plain && !twice?nowMs():0;
        ui.previous=plain?a:Act{};
        ui.pressed={};
        ui.dragging=false;
    }
    ui.dirty=true;
}
void frame() {
    if(!enabled || !gameFocused)return;
    if(bypass){
        if(mode()==Screen::None)bypass=false;
        return;
    }
    if(inFrame) {
        if (pipView.waiting && current==&pipView && nowMs()-pipView.lastClock>75) {
            pipView.lastClock=nowMs();
            paint();
        }
        return;
    }
    if(titlePending && current==&titleView){
        if(!atMainMenu())return;
        titlePending=ui.lock=false;
        ui.events.clear();ui.dirty=true;
    }
    if(current==&titleView && !atMainMenu())detach(false);
    if(current==&titleView){
        titleView.resume();
        // The external HR patch can re-show the title bitmap on fade-in or
        // focus restoration after our menu has already taken input.
        if(!ui.lock && !titleView.sent && ui.surface.ready()){
            int source=titleView.source();
            auto* original=lookup(source);
            if(original && !(original->flags&fo::WinFlags::Hidden)){
                ui.hide(source);ui.dirty=true;
            }
            if(ui.surface.owner->flags&fo::WinFlags::Hidden)ui.dirty=true;
        }
    }
    if(current==&pauseView)pauseView.resume();
    if(ui.lock) {
        if (closeAt && nowMs()-closeAt>1250) {nextScreenKey=0;fallback();}
        return;
    }
    if (!sfall::IsGameLoaded() && !saveView.picking && !atMainMenu() && !(sfall::GetLoopFlags()&sfall::OPTIONS))return;
    if (otherWindow()) {
        cancelGesture();
        return;
    }
    inFrame=true;
    if(sfall::IsGameLoaded() && player() && !saveView.picking)quests.scan();
    Screen desired=mode();
    bool inField=sfall::IsGameLoaded() && (sfall::GetLoopFlags()&~(sfall::COMBAT|sfall::PCOMBAT))==0;
    if (inField)survey.visit();
    session.tick(nowMs());
    deck.update(inField && desired==Screen::None);
    quickMap.update(inField && !deck.off);
    if (nextScreenKey && desired==Screen::None) {
        unsigned k=nextScreenKey;nextScreenKey=0;
        if (nowMs()-requestedAt<1500 && !(sfall::GetLoopFlags()&~(sfall::COMBAT|sfall::PCOMBAT))) {
            // The physical Ctrl/Alt may still be down. Submit the chosen
            // game command as an action, not as a second chord under those keys.
            for(int id:{Bag,Pip,AreaMap,Skills,Wait,Character}){
                if(unsigned(commands[id].original)==k){field.queueCommand(Command(id));break;}
            }
        }
    }
    if (ui.kind!=desired) {
        detach(false);
        if (desired!=Screen::None) startScreen(desired);
    }
    if (active() && (!current || !ui.surface.ready()))fallback();
    if (active()) {
        if (ui.dirty) paint();
        while (!ui.events.empty() && active()) {
            auto e=ui.events.front();
            ui.events.pop_front();
            process(e);
            if (active() && ui.dirty && !ui.events.empty()) paint();
        }
        if (active()) {
            long x=0,y=0;
            game::mouse_get_position(&x,&y);
            hover(ui.surface.localX(x),ui.surface.localY(y));
            auto now=nowMs();
            if (current)current->tick(now);
            if (ui.changed && now-ui.changed>3700) {ui.status.clear();ui.changed=0;ui.dirty=true;}
            if (!ui.tip.empty() && now-ui.lastHover>=DWORD(tooltipDelay) &&
                (int(ui.lastDraw-ui.lastHover)<tooltipDelay)) ui.dirty=true;
            if (ui.dirty) paint();
        }
    }
    inFrame=false;
    if(current==&titleView && titleView.openPreferences && atMainMenu() && !otherWindow()){
        titleView.openPreferences=false;
        detach(false);
        if(diagnostics)trace("open title preferences");
        int result=int(game::do_prefscreen(1));
        // A native fallback applies to this one visit only.
        if(current==&settingsView)detach(false);
        if(!current && atMainMenu() && !world::game_user_wants_to_quit){
            bypass=false;
            startScreen(Screen::Title);
            if(current==&titleView){
                titleView.focus=3;
                if(result<0)ui.message(tr("Настройки недоступны","Preferences unavailable"));
                paint();
            }else game::win_show(world::main_window);
        }
    }
}
#ifndef REFIT_PREVIEW
// Keep the surrounding sfall HELP scope. An early return falls back to
// Fallout's bitmap and help-specific palette. No map ticks run in the guide.
bool showFieldGuide(){
    if(!enabled || deck.off || inFrame || current || bypass || !player() || !gameFocused ||
       !(sfall::GetLoopFlags()&sfall::HELP) || screenW()<800 || screenH()<480)return false;
    guide.open=true;
    bool activeMap=game::map_disable_bk_processes()!=0;
    bool grid=game::gmouse_3d_is_on()!=0;
    int cursor=world::gmouse_current_cursor;
    if(grid)game::gmouse_3d_off();
    game::gmouse_set_cursor(1);
    startScreen(Screen::Guide);
    bool started=current==&guide;
    while(current==&guide && !guide.finished && !world::game_user_wants_to_quit){
        game::get_input();
        Sleep(5);
    }
    if(current==&guide)detach(false);
    guide.open=false;
    game::gmouse_set_cursor(cursor);
    if(grid)game::gmouse_3d_on();
    if(activeMap)game::map_enable_bk_processes();
    return started && !bypass;
}
// Mash's resizable renderer uses its own previous window placement on startup.
// Apply a requested *client* size once while the main menu is being initialized.
// Respect maximized, borderless and fullscreen profiles and allow manual resizing.
void fitGameWindow() {
    auto* path=".\\f2_res.ini";
    fieldPointer.windowed=GetPrivateProfileIntA("MAIN","WINDOWED",0,path)==1 &&
        !GetPrivateProfileIntA("INPUT","ALT_MOUSE_INPUT",0,path) &&
        !GetPrivateProfileIntA("Main","HiResMode",1,".\\ddraw.ini");
    if (GetPrivateProfileIntA("MAIN","WINDOWED",0,path)!=1 ||
        GetPrivateProfileIntA("MAIN","WINDOWED_FULLSCREEN",0,path) ||
        GetPrivateProfileIntA("MAIN","SCALE_2X",0,path) ||
        !GetPrivateProfileIntA("Profile","FitWindow",1,".\\Refit.ini")) return;
    HWND handle=(HWND)world::getInt(FO_VAR_GNW95_hwnd);
    RECT window{},client{},work{};
    if (!handle || IsZoomed(handle) || !(GetWindowLong(handle,GWL_STYLE)&WS_THICKFRAME) ||
        !GetWindowRect(handle,&window) || !GetClientRect(handle,&client)) return;
    MONITORINFO mi={sizeof(mi)};
    if (!GetMonitorInfo(MonitorFromWindow(handle,MONITOR_DEFAULTTONEAREST),&mi)) return;
    work=mi.rcWork;
    int frameW=window.right-window.left-client.right,frameH=window.bottom-window.top-client.bottom;
    int w=std::min<int>(work.right-work.left,GetPrivateProfileIntA("MAIN","SCR_WIDTH",0,path)+frameW);
    int h=std::min<int>(work.bottom-work.top,GetPrivateProfileIntA("MAIN","SCR_HEIGHT",0,path)+frameH);
    if (w-frameW<800 || h-frameH<480) return;
    if (w!=window.right-window.left || h!=window.bottom-window.top)
        SetWindowPos(handle,nullptr,work.left+(work.right-work.left-w)/2,work.top+(work.bottom-work.top-h)/2,
                     w,h,SWP_NOACTIVATE|SWP_NOZORDER);
    if (diagnostics) trace("requested "+statsPair(w-frameW,h-frameH)+" game "+statsPair(screenW(),screenH()));
}
// The original loop tests the actor's regular AP first. Its next instruction
// (the free-move check) is replaced only on the supported 1.02d instruction
// sequence. The Space and Enter handlers remain stock.
bool allowAutoEnd(){return letTurnFinish(enabled && !deck.off && worldInputAllowed());}
static __declspec(naked) void endOfMovement(){
    __asm {
        pushad
        call allowAutoEnd
        test al,al
        popad
        jnz finish
        push 0x422879
        retn
finish:
        push 0x4228A8
        retn
    }
}
void installAutoEnd(){
    constexpr BYTE check[]={0x83,0x3D,0x9C,0xD3,0x56,0x00,0x00,0x7E,0x2F};
    if(!std::memcmp(reinterpret_cast<const void*>(0x422870),check,sizeof(check)))
        sfall::MakeJump(0x422870,endOfMovement,2);
}
void install() {
    enabled=GetPrivateProfileIntA("Profile","Native",0,".\\Refit.ini")==1;
    if (!enabled) return;
    diagnostics=GetPrivateProfileIntA("Diagnostics","ScreenLog",0,".\\Refit.ini")!=0;
    trace("Refit / native init");
    installFieldCamera();
    installScreenActions();
    showGrowth=GetPrivateProfileIntA("Extras","GrowthPreview",0,".\\Refit.ini")!=0;
    installAutoEnd();
    installPassage();
    installAim();
    installDialog();
    installRecord();
    installUseOn();
    sfall::LoadGameHook::OnAfterGameInit() += fitGameWindow;
    sfall::LoadGameHook::OnAfterGameInit() += [](){gameEnglish=detectEnglish();settings.read();settings.apply();};
    sfall::LoadGameHook::OnGameModeChange() += changeMode;
    sfall::LoadGameHook::OnAfterNewGame() += [](){session.begin(0);};
    sfall::LoadGameHook::OnCombatEnd() += [](){session.time.request(EndCombat,nowMs());field.pendingRefill=option(AutoReload)!=0;};
    sfall::LoadGameHook::OnBeforeMapLoad() += []() {deck.leave();camera.entering=true;backdrop.clear();quickMap.held=false;quickMap.hide();survey=Survey{};};
    sfall::LoadGameHook::OnGameReset() += []() {
        quickMap.held=false;quickMap.hide();survey=Survey{};
        resetInput();detach(false);bypass=false;sprites.clear();quests=Quests{};logbook=EventLog{};
        deck.reset();camera.entering=true;field.reset();aimView=AimView{};clearConversation();recordView=RecordView{};useOn=UseOn{};session.reset();saveView=SaveView{};
        requestedRest=false;nextScreenKey=0;
    };
    sfall::OnMouseClick() += mouse;
    sfall::OnInputLoop() += frame;
}
#endif
} // namespace refit
