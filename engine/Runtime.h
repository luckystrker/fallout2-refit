// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace refit {
bool enabled=false;
bool inFrame=false;
bool bypass=false;
unsigned nextScreenKey=0;
DWORD requestedAt=0,closeAt=0;
View* viewFor(Screen k) {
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
bool heldMouse[2]={};
bool captureMouse() {return active() || heldMouse[0] || heldMouse[1] || deck.captured();}
void enqueue(int type,int code) {
    long x=0,y=0;
    game::mouse_get_position(&x,&y);
    auto& win=ui.surface;
    if (ui.events.size()<80)
        ui.events.push_back({type,code,win.localX(x),win.localY(y),ctrl(),shift(),alt()});
}
bool wheel(int delta) {
    if (!active()) return deck.wheel(delta);
    enqueue(3,delta>0?-1:1);
    return true;
}
bool key(unsigned scanCode,bool down) {
    static bool swallowed[256]={};
    if (!enabled || scanCode>=256) return false;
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
    if (scanCode==DIK_NUMPAD8) scanCode=DIK_UP;
    if (scanCode==DIK_NUMPAD2) scanCode=DIK_DOWN;
    if (scanCode==DIK_NUMPAD6) scanCode=DIK_RIGHT;
    if (scanCode==DIK_NUMPAD4) scanCode=DIK_LEFT;
    if (scanCode==DIK_NUMPADENTER) scanCode=DIK_RETURN;
    enqueue(0,scanCode);
    return true;
}
void mouse(unsigned button,bool down) {
    if (!enabled || button>=2)return;
    if (active()) {
        if (down || heldMouse[button])enqueue(down?1:2,button);
        heldMouse[button]=down;
    } else {
        if(!down)heldMouse[button]=false;
        deck.mouse(button,down);
    }
}

void detach(bool restore) {
    if (ui.kind==Screen::None) return;
    ui.lock=true;
    bool reveal=restore || (current && current->restoreOnExit());
    if(current)current->leave();
    current=nullptr;closeAt=0;
    ui.surface.destroy();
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
    if (k!=Screen::None) {deck.leave();quickMap.held=false;quickMap.hide();}
}
void startScreen(Screen k) {
    if (k==Screen::None || (k!=Screen::Saves && k!=Screen::Title && k!=Screen::Settings && !player()) || screenW()<800 || screenH()<480) return;
    auto* view=viewFor(k);
    if(!view)return;
    ui.kind=k;
    if(!view->available()){ui.kind=Screen::None;return;}
    auto r=view->layout();
    auto target=view->placement(r);
    int flags=fo::WinFlags::MoveOnTop|(view->exclusive()?fo::WinFlags::Exclusive:0);
    if (!ui.surface.create(r.w,r.h,target,flags)) {ui.kind=Screen::None;bypass=true;return;}
    current=view;
    int from=view->source();
    if(from>0)ui.hide(from);
    ui.background.reset(r.w,r.h);
    view->init();
    if (k==Screen::Trade && trading())survey.rememberService(contact(),Shop);
    if (k==Screen::Loot)noteSearched(contact());
    ui.dirty=true;
    trace("open "+num(int(k))+" "+statsPair(target.w,target.h)+" src="+num(from)+" view="+num(ui.surface.id));
}
void fallback() {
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
    if (inFight() && (scan==DIK_P || scan==DIK_Z)) {ui.message("Недоступно во время боя");return;}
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
void hover(int x,int y) {
    if (ui.mx==x && ui.my==y && ui.hit(x,y).action==ui.over)return;
    ui.mx=x; ui.my=y;
    if (ui.pressed.v!=Verb::None && std::abs(ui.downX-x)+std::abs(ui.downY-y)>5) ui.dragging=true;
    auto hot=ui.hit(x,y);
    if (hot.action!=ui.over || hot.hint!=ui.tip) {
        ui.over=hot.action;
        ui.tip=hot.hint;
        if(current)current->hover(hot.action);
        ui.lastHover=nowMs();
        ui.dirty=true;
    }
    if (ui.dragging) {
        if(ui.pressed.v==Verb::ScrollTrack)scrubStock(y);
        ui.dirty=true;
    }
}
void process(Event e) {
    if(!current)return;
    if (!e.type) {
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
        current->scroll(target.action,e.code);
    } else if (e.type==1) {
        if(ui.downButton>=0 && ui.downButton!=e.code)return;
        ui.downButton=e.code;ui.downX=e.x;ui.downY=e.y;
        ui.pressed=target.enabled?target.action:Act{};ui.dragging=false;
        if(ui.pressed.v==Verb::ScrollTrack){
            scrubStock(e.y,true);
            if(current==&useOn)useOn.info=0;
        }
    } else {
        if(ui.downButton!=e.code)return;
        ui.downButton=-1;
        Act a=target.action;
        bool twice=ui.previous==a && nowMs()-ui.lastClick<370 && !e.code;
        if(ui.pressed.v==Verb::ScrollTrack)scrubStock(e.y);
        else if (ui.dragging && !e.code) {
            current->drag(ui.pressed,a,e);
        }
        else if (a==ui.pressed && target.enabled) {
            if (a.v==Verb::Close) closeScreen();
            else current->click(a,e,twice);
        } else if (!target.enabled && !target.hint.empty()) ui.message(target.hint);
        ui.lastClick=twice?0:nowMs();
        ui.previous=a;
        ui.pressed={};
        ui.dragging=false;
    }
    ui.dirty=true;
}
void frame() {
    if(!enabled)return;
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
    if(current==&titleView && !atMainMenu())detach(false);
    if(current==&titleView)titleView.resume();
    if(current==&pauseView)pauseView.resume();
    if(ui.lock) {
        if (closeAt && nowMs()-closeAt>1250) {nextScreenKey=0;fallback();}
        return;
    }
    if (!sfall::IsGameLoaded() && !saveView.picking && !atMainMenu() && !(sfall::GetLoopFlags()&sfall::OPTIONS))return;
    if (otherWindow()) {
        ui.events.clear();ui.pressed={};ui.downButton=-1;ui.dragging=false;ui.dirty=true;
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
            if(k==DIK_Z)requestedRest=true;
            sfall::TapKey(k);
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
}
#ifndef REFIT_PREVIEW
// Mash's resizable renderer uses its own previous window placement on startup.
// Apply a requested *client* size once while the main menu is being initialized.
// Respect maximized, borderless and fullscreen profiles and allow manual resizing.
void fitGameWindow() {
    auto* path=".\\f2_res.ini";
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
    showGrowth=GetPrivateProfileIntA("Extras","GrowthPreview",0,".\\Refit.ini")!=0;
    installAutoEnd();
    installPassage();
    installAim();
    installDialog();
    installRecord();
    installUseOn();
    sfall::LoadGameHook::OnAfterGameInit() += fitGameWindow;
    sfall::LoadGameHook::OnAfterGameInit() += [](){settings.read();settings.apply();};
    sfall::LoadGameHook::OnGameModeChange() += changeMode;
    sfall::LoadGameHook::OnAfterNewGame() += [](){session.begin(0);};
    sfall::LoadGameHook::OnCombatEnd() += [](){session.time.request(EndCombat,nowMs());field.pendingRefill=option(AutoReload)!=0;};
    sfall::LoadGameHook::OnBeforeMapLoad() += []() {deck.leave();quickMap.held=false;quickMap.hide();survey=Survey{};};
    sfall::LoadGameHook::OnGameReset() += []() {
        quickMap.held=false;quickMap.hide();survey=Survey{};
        detach(false);bypass=false;sprites.clear();quests=Quests{};logbook=EventLog{};
        deck.reset();field.reset();aimView=AimView{};clearConversation();recordView=RecordView{};useOn=UseOn{};session.reset();saveView=SaveView{};
        requestedRest=false;nextScreenKey=0;
    };
    sfall::OnMouseClick() += mouse;
    sfall::OnInputLoop() += frame;
}
#endif
} // namespace refit
