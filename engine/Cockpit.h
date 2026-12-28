// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace refit {
struct Cockpit {
    FieldWindows pane;
    Dashboard board;
    QuickBelt belt;
    void foldButtons(){
        board.modesOpen=board.tools=false;board.modeSide=-1;
        pane.hide(Dock::Tools);pane.hide(Dock::Modes);
    }
    CrewPanel crew;
    std::deque<Gesture> pending;
    int original=-1;
    FieldOwner owner;
    fo::Window* saved=nullptr;
    bool live=false,off=false,hidden=false,busy=false,swallow=false,frozen=false;
    // sfall clears DIALOG before the original exit animation. Hold the
    // inert Refit bar through that SPECIAL interval as well as barter.
    bool dialogueBar=false;
    bool keepDialogueBar(DWORD flags)const{
        flags&=~(sfall::COMBAT|sfall::PCOMBAT);
        return ((flags&sfall::DIALOG) || (dialogueBar && flags==sfall::SPECIAL)) &&
            !(flags&(sfall::LOADGAME|sfall::WORLDMAP));
    }
    DWORD drawn=0;
    int barY() {return pane.exists(Dock::Bar)?pane.box(Dock::Bar).y:screenH();}
    void hideOriginal(){
        int id=world::interfaceWindow;
        auto* window=lookup(id);
        if(id>0 && window && !(window->flags&fo::WinFlags::Hidden)){
            original=id;saved=window;game::win_hide(id);
        }
    }
    void restore(){
        if(original>0 && saved && saved==lookup(original) && world::interfaceWindow==original && !game::intface_is_hidden())
            game::win_show(original);
        original=-1;saved=nullptr;
    }
    void leave(bool snapshot=false){
        // A confirmation, a quick save or an aimed attack can keep the current
        // strip as a passive backdrop. With H, keep both dashboards hidden.
        dialogueBar=false;
        frozen=snapshot && (live || frozen) && !off && original>0 && (hidden || pane.exists(Dock::Bar));
        if(live && !off)backdrop.remember(pane,hidden);
        trail.reset();objectsMenu.reset(pane);tactics.reset(frozen);camera.cancel(frozen);
        foldButtons();crew.close(pane);pane.clear(frozen && !hidden);
        if(!frozen)restore();
        live=false;owner={};swallow=false;
        pending.clear();field.queue.clear();field.ammoMenu=field.targetSlot=-1;
    }
    void reset(){leave();backdrop.clear();off=hidden=false;belt=QuickBelt{};board=Dashboard{};crew=CrewPanel{};inventoryMember=-1;feed={};}
    // A player who opens a second small menu expects to reach every row of
    // that menu. Keep the hands and the rail, and fold the previous popup.
    void makeRoom(bool keepHistory=false){
        foldButtons();crew.close(pane);
        if(!keepHistory && logbook.expanded){logbook.expanded=false;pane.hide(Dock::Log);}
        if(field.ammoMenu!=-1){field.ammoMenu=-1;pane.hide(Dock::Ammo);}
        field.targetSlot=-1;
        if(objectsMenu.open())objectsMenu.clear(pane);
        pane.changed=true;
    }
    bool closePopup(){
        if(objectsMenu.back(pane))return true;
        if(board.modesOpen || board.tools){foldButtons();pane.changed=true;return true;}
        if(field.ammoMenu!=-1){field.ammoMenu=-1;pane.hide(Dock::Ammo);}
        else if(field.targetSlot!=-1)field.targetSlot=-1;
        else if(crew.close(pane)){}
        else if(logbook.expanded){logbook.expanded=false;pane.hide(Dock::Log);}
        else return false;
        pane.changed=true;return true;
    }
    bool press(unsigned scan){
        if(!worldInputAllowed() || blockedByGame())return false;
        if(scan==DIK_F8 && !ctrl() && !alt() && !shift()){
            off=!off;
            if(off){leave();backdrop.clear();}
            return true;
        }
        if(off || !live || !owner.matches())return false;
        if(scan==DIK_ESCAPE)trail.abort();
        if(scan==DIK_ESCAPE && closePopup())return true;
        if(scan==DIK_NUMPAD7 && !ctrl() && !shift() && !alt() &&
           keys.find(DIK_NUMPAD7)==NoCommand && keys.get(Center)==DIK_HOME)scan=DIK_HOME;
        if(!field.press(scan))return false;
        auto id=keys.find(chord(scan,ctrl(),shift(),alt()));
        if(id>=North && id<=East)camera.tap(id);
        return true;
    }
    bool useMouse(){
        return live && !hidden && worldInputAllowed() && !blockedByGame() && owner.matches();
    }
    bool captured()const{return swallow || pane.left || pane.right;}
    void mouse(unsigned button,bool down){
        if(button>1)return;
        bool& own=button?pane.right:pane.left;
        if(!down && own){own=false;swallow=true;}
        else if(!down){
            if(!button && useMouse() && !objectsMenu.open() && world::gmouse_3d_current_mode==0){
                pane.updatePoint();
                if(pane.hover==Dock::None && insideMap(pane.x,pane.y))trail.note(cursorTile(pane.x,pane.y));
            }
            return;
        }
        if(!useMouse()){
            if(!down && pane.capture!=Dock::None)pane.cancelPress();
            return;
        }
        long x=0,y=0;fieldPointer.read(x,y);auto hit=pane.point(x,y);
        if(down){
            trail.abort();
            if(pane.capture!=Dock::None){own=true;return;}
            if((board.modesOpen && pane.hover!=Dock::Modes && hit.action.v!=Verb::ShowModes) ||
               (board.tools && pane.hover!=Dock::Tools && hit.action.v!=Verb::ShowTools)){
                foldButtons();pane.changed=true;
                if(pane.hover==Dock::None){own=true;return;}
            }
            if(pane.hover==Dock::None && (crew.member!=-1 || crew.commandsOpen || field.targetSlot!=-1 || logbook.expanded)){
                makeRoom();own=true;return;
            }
            if(field.ammoMenu<0 && objectsMenu.press(pane,button!=0)){
                if(objectsMenu.open())crew.close(pane);
                own=true;return;
            }
            if(field.ammoMenu>=0 && pane.hover!=Dock::Ammo && hit.action.v!=Verb::Magazine){
                closePopup();own=true;return;
            }
            if(pane.hover==Dock::None)return;
            pane.downX=x;pane.downY=y;own=true;
            pane.capture=pane.hover;
            pane.press=pane[pane.hover].pressed=hit.action;
            pane.moved=false;
            pane.changed=true;
        }else if(pane.capture!=Dock::None){
            if(pane.left || pane.right)return;
            if(pending.size()<8 && pane.press.v!=Verb::None &&
               (pane.moved || (pane.press==hit.action && hit.enabled)))
                pending.push_back({pane.press,hit.action,bool(button),ctrl(),pane.moved,owner,nowMs()});
            pane[pane.capture].pressed={};
            pane.moved=false;pane.press={};pane.capture=Dock::None;
            pane.dragged.destroy();pane.changed=true;
        }
    }
    bool wheel(int delta){
        if(hidden && live)return camera.wheel(delta);
        if(!useMouse())return false;
        pane.updatePoint();
        int dir=delta>0?-1:1;
        if(pane.hover==Dock::Menu || objectsMenu.open())objectsMenu.page+=dir;
        else if(pane.hover==Dock::Turns)tactics.order.offset+=dir;
        else if(crew.scroll(pane.hover,dir)){}
        else if(pane.hover==Dock::Ammo)board.offset+=dir;
        else if(pane.hover==Dock::Log || pane.over.v==Verb::History || pane.over.v==Verb::Bottom || pane.over.v==Verb::LogSize)
            board.monitor.scroll(dir);
        else return pane.hover!=Dock::None || camera.wheel(delta);
        pane.changed=true;return true;
    }
    long run(Gesture g,bool& useHand){
        auto a=g.a;
        if(a.v==Verb::WorldLabel && g.right)makeRoom();
        if(objectsMenu.action(pane,g))return -1;
        if(a.v==Verb::Turn || a.v==Verb::TurnPage){tactics.order.click(a);return -1;}
        if((a.v>=Verb::Portrait && a.v<=Verb::Growth) || (g.drag && g.b.v==Verb::Portrait))
            return crew.action(pane,g);
        if(g.drag){
            if(a.v==Verb::HotSlot && g.b.v==Verb::HotSlot){
                field.targetSlot=-1;swapAssignment(player(),a.n,g.b.n);
            }
            return -1;
        }
        if(a.v==Verb::BeltLatch){command(ToggleBelt);return -1;}
        if(a.v==Verb::ShowTools){
            bool open=!board.tools;makeRoom();board.tools=open;clickSound();
            return -1;
        }
        if(a.v==Verb::ShowModes){
            bool open=!board.modesOpen;makeRoom();
            if(g.right)return command(ChangeMode);
            board.modesOpen=open;board.modeSide=activeHand();clickSound();
            return -1;
        }
        if(a.v==Verb::Trigger || a.v==Verb::Attack)foldButtons();
        if(a.v==Verb::LogSize)return command(Expand);
        if(a.v==Verb::Bottom){logbook.offset=0;logbook.changed=true;return -1;}
        if(a.v==Verb::Cancel){closePopup();return -1;}
        if(a.v==Verb::Trigger && a.n==0)return 27;
        if(a.v==Verb::Trigger)return command(Command(a.n));
        if(a.v==Verb::HotSlot){
            if(g.right && g.ctrl){assign(player(),a.n,0);field.targetSlot=-1;return -1;}
            auto quick=shortcut(player(),a.n);
            if(g.right && quick.kind==drug && quick.count){
                if(field.targetSlot!=a.n && !quickReady())return -1;
                bool cancel=field.targetSlot==a.n;makeRoom();field.targetSlot=cancel?-1:a.n;
                if(field.targetSlot>=0)logbook.add(quick.title+tr("   /   Выберите портрет или нажмите Esc","   /   Choose a portrait or press Esc"),amber);
                return -1;
            }
            field.targetSlot=-1;
            if(g.right && quick.kind==weapon){useQuick(a.n,true);return -1;}
            return field.execute(Command(Slot1+a.n));
        }
        if(!canAct())return -1;
        if(a.v==Verb::Hand){
            Arm arm;arm.read(a.n);
            if(arm.blocked)return -1;
            if(!arm.active){activateHand(a.n);if(!g.right)return -1;}
            if(g.right){game::intface_toggle_item_state();return -1;}
            if(arm.mode==5){makeRoom();field.load(a.n);return -1;}
            useHand=affordable(arm.current().cost);
        }
        if(a.v==Verb::Attack){
            Arm arm;arm.read(a.pane);
            if(!arm.active || arm.blocked)return -1;
            if(a.n==5)field.load(a.pane,g.right);
            else if(arm.select(a.n))clickSound();
        }
        if(a.v==Verb::Magazine){
            if(field.ammoMenu==a.n)closePopup();
            else{makeRoom();field.ammoMenu=a.n;board.offset=0;}
        }
        if(a.v==Verb::Rounds && field.ammoMenu==a.pane && explicitLoad(a.pane,a.n))closePopup();
        return -1;
    }
    int command(Command id){
        if(id==ToggleBelt){
            field.targetSlot=-1;foldButtons();field.ammoMenu=-1;pane.hide(Dock::Ammo);
            belt.toggle();pane.changed=true;clickSound();return -1;
        }
        if(id==Expand)makeRoom(true);
        if(id==Reload)makeRoom();
        if(id==Orders){
            if(!crew.commandsOpen)makeRoom();
            crew.toggle(pane);return -1;
        }
        if(id>=Gather && id<=HealTeam){partyCommand(id);crew.pauseUntil=nowMs()+9000;return -1;}
        if(id==HideHud){
            hidden=!hidden;
            if(hidden){makeRoom();objectsMenu.reset(pane);pane.clear();}
            else pane.changed=true;
            return -1;
        }
        if(id==Center && lens.live){camera.focus(player(),true);return -1;}
        if(id==ChangeMode && canAct()){game::intface_toggle_item_state();return -1;}
        return field.execute(id);
    }
    long input(long native){
        if(!enabled || off || busy)return native;
        if(!live || !worldInputAllowed() || blockedByGame() || !owner.matches()){
            pending.clear();field.queue.clear();return native;
        }
        busy=true;
        if(!objectsMenu.open() && pending.empty() && field.queue.empty())trail.tick(crew.pauseUntil);
        int event=-1;
        bool useHand=false;
        if(field.pendingRefill && !inFight() && canAct()){field.pendingRefill=false;refillTeam();}
        while(!pending.empty()){
            auto g=pending.front();pending.pop_front();
            if(!g.owner.matches() || nowMs()-g.when>450)continue;
            pane.changed=true;
            event=run(g,useHand);
            break;
        }
        if(!useHand && event<0 && !field.queue.empty() && worldInputAllowed()){
            auto request=field.queue.front();field.queue.pop_front();
            if(request.owner.matches() && nowMs()-request.at<450){event=command(request.id);pane.changed=true;}
        }
        busy=false;
        // A weapon click can run the entire combat loop before returning.
        // Let nested polls handle the next turn and consume this click once.
        if(useHand){game::intface_use_item();return -1;}
        return event>0?event:native;
    }
    bool paintBar(){
        int z=fieldZoom(),w=limit(screenW()*1000/z,800,1112),h=dashboardHeight;
        int sw=std::min(screenW(),w*z/1000),sh=h*z/1000;
        Rect r{(screenW()-sw)/2,screenH()-sh,sw,sh};
        if(!pane.paint(Dock::Bar,r,w,h,[&](Panel& p){board.draw(p,pane.over);}))return false;
        hideOriginal();
        if(logbook.expanded){
            int lw=limit(w/2,395,560),lh=limit((r.y-turnMargin(z))*1000/z-12,140,350);
            auto where=Rect{r.x,r.y-lh*z/1000,lw*z/1000,lh*z/1000};
            pane.paint(Dock::Log,where,lw,lh,[&](Panel& p){
                board.monitor.draw(p,{0,0,lw,lh});
            });
        }else pane.hide(Dock::Log);
        if(field.ammoMenu>=0){
            auto* gun=handItem(player(),field.ammoMenu);
            auto n=int(cartridges(player(),gun).size());
            int aw=464,ah=86+49*limit(n,1,4);
            auto where=Rect{r.right()-aw*z/1000,r.y-ah*z/1000,aw*z/1000,ah*z/1000};
            pane.paint(Dock::Ammo,where,aw,ah,[&](Panel& p){board.ammunition(p,field.ammoMenu);});
        }else pane.hide(Dock::Ammo);
        auto& arm=board.hands[activeHand()];
        if(board.modesOpen && (arm.side!=board.modeSide || arm.blocked || arm.modes.size()<2))foldButtons();
        if(board.tools || board.modesOpen){
            int tw=322,th=board.tools?254:65+34*int(arm.modes.size());
            Rect where{r.right()-tw*z/1000,r.y-th*z/1000,tw*z/1000,th*z/1000};
            pane.paint(board.tools?Dock::Tools:Dock::Modes,where,tw,th,[&](Panel& p){
                if(board.tools)board.commandsPanel(p);else board.modes(p);
            });
        }
        belt.show(pane,r.y,board.tools || board.modesOpen || field.ammoMenu>=0 || objectsMenu.open());
        return true;
    }
    void update(bool inField){
        swallow=false;
        bool showing=inField && !off && screenW()>=800 && screenH()>=480 && inLocation() &&
            !game::intface_is_hidden() && world::interfaceWindow>0 && lookup(world::interfaceWindow);
        bool prompt=showing && blockedByGame();
        if(frozen){
            if(dialogueBar && !inField && keepDialogueBar(sfall::GetLoopFlags()) &&
               original==world::interfaceWindow && saved==lookup(original)){
                hideOriginal();
                return;
            }
            dialogueBar=false;
            if(ui.kind==Screen::Aim || (prompt && saved==lookup(original) && original==world::interfaceWindow))return;
            if(!inField && !saveView.picking &&
                (sfall::GetLoopFlags()&~(sfall::COMBAT|sfall::PCOMBAT))==sfall::SAVEGAME)return;
            frozen=false;
        }
        if(inField && sfall::IsGameLoaded())feed.read();
        if(!showing || prompt){
            if(live || original!=-1)leave(prompt && live);
            return;
        }
        if(!live || !owner.matches()){
            if(live){
                pending.clear();field.queue.clear();pane.cancelPress();
                camera.resetPan();
                quickMap.held=false;inventoryMember=-1;
            }
            makeRoom();live=true;owner=FieldOwner::now();
            pane.changed=true;field.targetSlot=field.ammoMenu=-1;
            pane.hide(Dock::Ammo);
        }
        pane.updatePoint(true);
        camera.begin(pane,hidden?screenH():screenH()-dashboardHeight*fieldZoom()/1000);
        tactics.update(pane,board,camera.height,hidden);
        lens.refresh();
        if(hidden || pane.exists(Dock::Bar))hideOriginal();
        if(hidden)return;
        if(!pane.changed && !logbook.changed && nowMs()-drawn<88){pane.hint();pane.showDrag();return;}
        Font f;
        if(!paintBar()){leave();return;}
        crew.show(pane,barY());
        tactics.order.show(pane);
        objectsMenu.show(pane,barY());
        pane.changed=false;logbook.changed=false;drawn=nowMs();
        pane.hint();pane.showDrag();
    }
};
Cockpit deck;
long __stdcall fieldInput(long native){
    if(enabled && !deck.busy)session.idle(native);
    return deck.input(native);
}
} // namespace refit
