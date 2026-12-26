// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace refit {
// Translate user bindings into native *game events* at the outer Fallout loop.
// No synthetic system keys and no recursive call to the main input handler.
bool gameFocused=true;
bool worldInputAllowed(){
    unsigned m=sfall::GetLoopFlags();
    return enabled && gameFocused && !bypass && sfall::IsGameLoaded() && ui.kind==Screen::None &&
        !(m&~(sfall::COMBAT|sfall::PCOMBAT)) && (!(m&sfall::COMBAT) || (m&sfall::PCOMBAT)) &&
        !world::game_user_wants_to_quit && inLocation() && !game::game_ui_is_disabled();
}
int engineEvent(int scan){
    switch(scan){
        case DIK_TAB:return 9;case DIK_SPACE:return 32;case DIK_RETURN:return 13;
        case DIK_HOME:return 327;case DIK_ESCAPE:return 27;
        case DIK_F1:case DIK_F2:case DIK_F3:case DIK_F4:case DIK_F5:case DIK_F6:case DIK_F7:
            return 315+scan-DIK_F1;
        case DIK_SLASH:return '/';case DIK_COMMA:return ',';case DIK_PERIOD:return '.';
        case DIK_MINUS:return '-';case DIK_EQUALS:return '=';
        case Ctrl+DIK_P:return 16;
    }
    auto s=scanName(scan);
    if(s.size()==1 && s[0]>='A' && s[0]<='Z')return 'a'+s[0]-'A';
    if(s.size()==1 && s[0]>='0' && s[0]<='9')return s[0];
    return -1;
}
bool screenCommand(Event e){
    if(!current || current->editing() || current->modal() || (e.ctrl && e.code==DIK_F))return false;
    int active=ui.kind==Screen::Inventory?Bag:ui.kind==Screen::Journal?Pip:
        ui.kind==Screen::Area?AreaMap:ui.kind==Screen::Skills?Skills:ui.kind==Screen::Record?Character:0;
    if(!active || (e.code>=DIK_1 && e.code<=DIK_0 && !e.ctrl))return false;
    auto id=keys.find(chord(e.code,e.ctrl,e.shift,e.alt));
    if(id==active){closeScreen();return true;}
    if(id==Wait && active==Pip){pipView.toggleRest();return true;}
    if(id==Bag || id==Pip || id==AreaMap || id==Skills || id==Wait || id==Character){
        fieldAfterClose(commands[id].original);return true;
    }
    // Do not let an old native letter close an unrelated remapped screen.
    return e.code==commands[active].original && !modifier(e.code) && !e.ctrl && !e.alt;
}
// A physical press may predate a party-control switch. Capture the actor
// when accepting the press and check it again at release and dispatch.
struct FieldOwner {
    Obj* actor=nullptr;
    Obj* turn=nullptr;
    int id=-1;
    DWORD phase=0;
    static DWORD mode(){return sfall::GetLoopFlags()&(sfall::COMBAT|sfall::PCOMBAT);}
    static FieldOwner now(){
        auto phase=mode();
        return {player(),(phase&sfall::COMBAT)?world::combat_turn_obj:nullptr,
            player()?int(player()->id):-1,phase};
    }
    bool matches()const{
        if(!actor || actor!=player() || phase!=mode())return false;
        return id==int(player()->id) && (!(phase&sfall::COMBAT) || turn==world::combat_turn_obj);
    }
};
struct FieldControls {
    struct Pending {Command id;DWORD at;FieldOwner owner;};
    std::deque<Pending> queue;
    bool pendingRefill=false;
    int ammoMenu=-1,targetSlot=-1;
    void reset(){queue.clear();pendingRefill=false;ammoMenu=targetSlot=-1;}
    bool load(int side,bool pick=false){
        auto* gun=handItem(player(),side);
        if(!gun || game::item_get_type(gun)!=weapon)return false;
        if(gun->protoId==390){
            if(side!=activeHand())return false;
            Arm solar;solar.read(side);
            if(solar.select(5))game::intface_use_item();
            return true;
        }
        auto options=cartridges(player(),gun);
        int autoType=ammoChoice(gun,options);
        if(!pick && autoType>0 && gun->item.charges<game::item_w_max_ammo(gun))return loadGun(player(),side,autoType,false);
        if(!options.empty()){ammoMenu=side;return true;}
        logbook.add(tr("Нет подходящих боеприпасов","No matching ammo"),amber);return false;
    }
    bool queueCommand(Command id){
        if(queue.size()>=6)return false;
        queue.push_back({id,nowMs(),FieldOwner::now()});return true;
    }
    bool press(int scan){
        if(!worldInputAllowed() || (scan==DIK_F4 && alt()))return false;
        auto code=chord(scan,ctrl(),shift(),alt());
        auto id=keys.find(code);
        if(id==Glance){quickMap.key=scan;quickMap.held=true;return true;}
        if(id==Outline || id==Labels)return !modifier(scan);
        if(id>=North && id<=East || id==Range)return true;
        if(id!=NoCommand){queueCommand(id);return true;}
        if(modifier(scan))return false;
        if(!alt()){
            // Suppress only commands that have actually moved. Keep normal
            // Esc, Ctrl+S/L aliases and unbound sfall keys available.
            for(int i=1;i<CommandCount;++i){
                int original=commands[i].original;
                if(original && keys.get(i)!=original && (original==code || (shift() && original==scan && !ctrl())))return true;
            }
        }
        return false;
    }
    int execute(Command command){
        if(command==Pip || command==Wait)requestedRest=command==Wait;
        if(command>=Slot1 && command<=Slot10){
            targetSlot=-1;
            auto h=shortcut(player(),command-Slot1);
            if(h.skill>=0)return '1'+h.skill;
            if(h.count)useQuick(command-Slot1);
            else logbook.add(h.pid?h.title+tr("   /   Нет в запасе","   /   Out of stock"):tr("Слот не назначен","Unassigned slot"),amber);
            return -1;
        }
        if(command==Reload){load(activeHand());return -1;}
        if(command==Expand){logbook.expanded=!logbook.expanded;logbook.changed=true;return -1;}
        if(command==EndTurn || command==EndFight)if(!inFight())return -1;
        return engineEvent(commands[command].original);
    }
};
FieldControls field;
} // namespace refit
