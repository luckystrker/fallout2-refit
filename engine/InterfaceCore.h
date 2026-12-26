// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace refit {
enum class Screen { None, Inventory, Loot, Trade, Journal, Area, Map, Settings, Saves, Skills, Record, Talk, Title, Pause, Aim, UseOn, Guide };
enum class Verb {
    None, Close, Basic, Select, Back, Forward, Page, Prev, Next, Source, Group, Other,
    Find, Clear, Language, Filter, Sort, Direction, Show, Hand, Gear, Transfer, ItemUse, Drop, Unload,
    Pin, Mark, MarkType, Shortcut, Cancel, Quantity, Minimum, Maximum, Minus, Plus, Confirm,
    More, TakeAll, SellAll, Balance, Deal, Table, Cash, Toggle, Button, Inspect, Scroll, Display,
    Compact, Recipient, TransferTo, AddOffer, Revise, Abort, AcceptLoss, CashLess, CashMore, CashAuto, CashMax, Payment, SubBag, Owner, EmptyTray,
    Trigger, Attack, Reload, Magazine, Rounds, Indicator, History, LogSize, HotSlot, ClearSlot, Top, Bottom,
    Portrait, Order, TeamOrder, TeamMenu, Details, Disposition, SquadPage, Growth, Turn, TurnPage,
    WorldLabel, WorldTarget, WorldAction, WorldSkill, WorldRoot, WorldPage, WorldOpen, WorldBack, WorldExit, AimPart, PassTo, Compare, ScrollTrack, RetryLoot,
    ShowModes, ShowTools, BeltLatch, Rail, Tactic, TacticValue, AutoEquip, Entrance
};
struct Act {
    Verb v=Verb::None;
    int n=0, pane=0;
    bool operator==(Act other) const {return v==other.v && n==other.n && pane==other.pane;}
    bool operator!=(Act other) const {return !(*this==other);}
};
struct Hotspot {
    Rect box;
    Act action;
    Str hint;
    bool enabled;
    int first=0,last=0;
};
struct Event {
    int type; // 0 scan code, 1 mouse down, 2 mouse up, 3 wheel
    int code;
    int x=0,y=0;
    bool ctrl=false,shift=false,alt=false;
};
} // namespace refit
#include "TextEntry.h"
namespace refit {
// Track modifiers at the same point DirectInput reports each key. Polling the
// Windows state afterwards loses short chords between consecutive engine frames.
bool heldKeys[256]={};
bool ctrl() {return heldKeys[DIK_LCONTROL] || heldKeys[DIK_RCONTROL];}
bool shift() {return heldKeys[DIK_LSHIFT] || heldKeys[DIK_RSHIFT];}
bool alt() {return heldKeys[DIK_LMENU] || heldKeys[DIK_RMENU];}
bool diagnostics=false;
int tooltipDelay=400, uiScale=0;
DWORD nowMs() {return GetTickCount();}
void trace(const Str& line) {
    FILE* fp=nullptr;
    if (!fopen_s(&fp,"Refit.log","a") && fp) {
        std::fprintf(fp,"%lu  %s\n",nowMs(),line.c_str());
        std::fclose(fp);
    }
}
// Eight-byte, case-sensitive sfall variables are carried by the current save.
Str prefKey(char group,int id) {
    char key[10];
    std::snprintf(key,sizeof key,"Rf%c%05X",group,unsigned(id)&0xfffff);
    return key;
}
int pref(char group,int id) {return sfall::GetGlobalVar(prefKey(group,id).c_str());}
void setPref(char group,int id,int v) {sfall::SetGlobalVar(prefKey(group,id).c_str(),v);}
bool flip(char group,int id) {bool v=!pref(group,id);setPref(group,id,v);return v;}
void clickSound(bool heavy=false) {game::gsound_play_sfx_file(heavy?"ib1p1xx1":"ib2p1xx1");}
fo::Window* lookup(int wid) {
    if (wid<0 || wid>=50 || unsigned(world::window_index[wid])>=unsigned(world::num_windows)) return nullptr;
    auto* it=util::GetWindow(wid);
    return it && it->wID==wid?it:nullptr;
}
struct Surface {
    int id=-1;
    Rect rect;
    Canvas raster;
    fo::Window* owner=nullptr;
    bool ready() const {return id>0 && owner && lookup(id)==owner;}
    bool create(int w,int h,Rect target,int flags=fo::WinFlags::Exclusive|fo::WinFlags::MoveOnTop) {
        if (target.w<=0 || target.h<=0 || target.right()>screenW() || target.bottom()>screenH()) return false;
        id=game::win_add(target.x,target.y,target.w,target.h,(flags&fo::WinFlags::Transparent)?0:black,flags|fo::WinFlags::Hidden);
        owner=lookup(id);
        if (!ready()) {id=-1; return false;}
        rect=target;
        raster.reset(w,h);
        return true;
    }
    void destroy() {
        if (ready()) game::win_delete(id);
        id=-1; owner=nullptr;
    }
    void show() {
        if (!ready() || !owner->surface) return;
        raster.scaleTo(owner->surface,owner->width,owner->height);
        if (owner->flags&fo::WinFlags::Hidden) game::win_show(id);
        else game::win_draw(id);
    }
    int localX(int x) const {return rect.w && x>=rect.x?(x-rect.x)*raster.w/rect.w:-1;}
    int localY(int y) const {return rect.h && y>=rect.y?(y-rect.y)*raster.h/rect.h:-1;}
};
Rect centerRect(int w,int h,int scale) {
    int maxScale=std::min((screenW()-6)*1000/w,(screenH()-6)*1000/h);
    int k=scale?scale:((maxScale>=2000)?2000:(maxScale>=1500?1500:1000));
    k=std::min(k,maxScale);
    int aw=w*k/1000,ah=h*k/1000;
    return {(screenW()-aw)/2,(screenH()-ah)/2,aw,ah};
}

struct Panel {
    Screen kind=Screen::None;
    Surface surface;
    Canvas background;
    TextEntry editor;
    std::vector<Hotspot> areas;
    std::deque<Event> events;
    std::vector<std::pair<int,fo::Window*>> hidden;
    int reply=-1;
    int mx=-1,my=-1,downX=0,downY=0,downButton=-1,grabY=0,grabFirst=-1;
    Act over,pressed,previous;
    bool dirty=false,dragging=false,lock=false,english=false;
    DWORD lastHover=0,lastClick=0,changed=0,lastDraw=0;
    Str status,tip;
    void message(Str s) {status=std::move(s);lastHover=changed=nowMs();dirty=true;}
    void hide(int id) {
        auto* win=lookup(id);
        if (!win || id<=0 || id==surface.id || (win->flags&fo::WinFlags::Hidden)) return;
        game::win_hide(id);
        if(std::none_of(hidden.begin(),hidden.end(),[&](auto& p){return p.first==id && p.second==win;}))
            hidden.push_back({id,win});
    }
    void reveal() {
        for (auto pair:hidden) if (lookup(pair.first)==pair.second) game::win_show(pair.first);
        hidden.clear();
    }
    Hotspot hit(int x,int y) const {
        for(auto it=areas.rbegin();it!=areas.rend();++it) if (it->box.inside(x,y)) return *it;
        return {};
    }
    void add(Rect r,Act a,Str hint={},bool on=true) {
#ifdef REFIT_PREVIEW
        preview::verifyAlphabet(hint);
#endif
        areas.push_back({r,a,std::move(hint),on});
    }
    void keycap(Rect r,Act cmd,Str caption,Str hint={},bool active=false,bool enabled=true) {
        auto &c=surface.raster;
        bool down=(cmd==pressed || active) && enabled;
        bool hot=(cmd==over) && enabled;
        c.panel(down?222:221,{0,0,137,34},r,9,7);
        Rect title=r; title.y+=down?1:0;
        if (active && r.w>45) {
            if(widthOf(caption)<=r.w-21){
                c.decal(83,r.x+6,r.cy()-2);
                title.x+=6;title.w-=6;
            }else c.rim(r.inner(2),olive,green);
        }
        c.text(title.inner(2),caption,enabled?(hot?cream:(active?green:brass)):209,1,true);
        add(r,cmd,hint,enabled);
    }
    void action(Rect r,Act cmd,Str caption,int icon,Str hint={},bool enabled=true) {
        auto& c=surface.raster;
        bool hot=cmd==over && enabled,down=cmd==pressed && enabled;
        c.panel(down?222:221,{0,0,137,34},r,9,7);
        if(icon>0) {
            bool pair=icon==253||icon==255||icon==257||icon==259||icon==261||icon==263||icon==265||icon==302||icon==304||icon==435;
            Rect glyph{r.x+5,r.y+2,26,r.h-4};
            c.fit(artBase+icon-(hot && pair?1:0),glyph);
            if (!enabled)c.dim(glyph);
        }
        c.text({r.x+34,r.y+int(down),r.w-40,r.h},caption,enabled?(hot?cream:brass):211,0,true);
        add(r,cmd,hint,enabled);
    }
    void push(Rect r,Act cmd,Str caption,Str hint={},bool enabled=true) {
        auto& c=surface.raster;
        c.plate(r);
        c.decal((cmd==pressed || !enabled)?9:8,r.x+10,r.cy()-8);
        c.text({r.x+27,r.y,r.w-33,r.h},caption,enabled?(cmd==over?cream:brass):210,1,true);
        add(r,cmd,hint,enabled);
    }
    void header(Rect r,Str title) {
        auto& c=surface.raster; c.plate(r);
        Font large(103);
        title=upper(title);
        // Character and container names can be wider than the title plate.
        // Prefer the original small face over truncating the display face.
        if(rawWidth(displayText(title))>r.w-8){
            Font standardFace(101);
            c.text(r.inner(4),title,brass,1,true);
        }else c.text(r.inner(4),title,brass,1,true);
    }
    // Keep the bottom readout clear, including after a click when the
    // cursor stays on the same control. Long hints still fit at the top.
    Rect hintBounds(int w,int h) const {
        auto& c=surface.raster;
        int x=limit(mx+12,3,c.w-w-3),y=limit(my+24,3,c.h-h-3);
        if(y+h>c.h-65 && my>=h+15)y=my-h-12;
        return {x,y,w,h};
    }
    void tooltip() {
        if (dragging || over.v==Verb::Find || tip.empty() || nowMs()-lastHover<DWORD(tooltipDelay)) return;
        auto& c=surface.raster;
        int w=std::min({widthOf(tip)+24,395,c.w-6});
        auto h=std::min(c.h-6,int(wrap(tip,w-18).size())*(fontHeight()+2)+16);
        auto r=hintBounds(w,h);
        c.fill(r,100);c.rim(r,223,black);
        c.paragraph({r.x+9,r.y+8,w-18,h-14},tip,cream);
    }
    void search(Rect r,int pane,Str query,bool edit,const Str& caption=tr("Поиск","Search")) {
        auto& c=surface.raster;
        c.slit({r.x,r.y,r.w-74,r.h});
        editor.draw(c,{r.x+10,r.y,r.w-93,r.h},query.empty()&&!edit?caption+"  [Ctrl+F]":query,edit,pane,edit?green:query.empty()?olive:soft);
        add({r.x,r.y,r.w-74,r.h},{Verb::Find,0,pane},tr("Найти по названию в этом списке","Find an item in this list"));
        keycap({r.right()-72,r.y,40,r.h},{Verb::Language,0,pane},english?"EN":tr("РУ","RU"),tr("Tab меняет раскладку","Tab switches the keyboard layout"));
        keycap({r.right()-30,r.y,30,r.h},{Verb::Clear,0,pane},"X",tr("Очистить строку","Clear search"));
    }
};
Panel ui;
void requestAction(int native,int fallbackScan);
void closeScreen();
void fallback();
Canvas& canvas() {return ui.surface.raster;}
} // namespace refit
