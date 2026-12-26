// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace refit {
// Each controller owns its input, never the lifetime of a Fallout window.
// The native loop remains in charge of pause, cancellation, costs and scripts.
struct View {
    virtual ~View()=default;
    virtual Rect layout()const{return {0,0,screenW()<1100?792:1088,556};}
    virtual Rect placement(Rect r)const{return centerRect(r.w,r.h,uiScale);}
    virtual int source()const{return -1;}
    virtual bool available()const{return source()<0 || lookup(source())!=nullptr;}
    virtual bool exclusive()const{return true;}
    virtual bool editing()const{return false;}
    virtual bool modal()const{return false;}
    virtual bool showHints()const{return true;}
    virtual bool restoreOnExit()const{return false;}
    virtual void init()=0;
    virtual void draw()=0;
    virtual void tick(DWORD){}
    virtual void leave(){}
    virtual void key(Event e){if(e.code==DIK_ESCAPE)closeScreen();}
    virtual void click(Act,Event,bool){}
    virtual void scroll(Act,int){}
    virtual void seek(int,int){}
    virtual void drag(Act,Act,Event){}
    virtual void hover(Act){}
    virtual void close(){sfall::TapKey(DIK_ESCAPE);}
};
View* current=nullptr;
bool requestedRest=false;
void fieldAfterClose(unsigned scan);
struct BagView final:View {
    Rect layout()const override{return {0,0,inventoryWidth(),invH};}
    int source()const override{return world::i_wid;}
    bool available()const override{
        return lookup(world::i_wid) && world::inven_dude && (ui.kind==Screen::Inventory || exchangeAllowed(ui.kind));
    }
    bool editing()const override{return bag.edit>=0;}
    bool modal()const override{return exchangeOpen()?exchangeModal():bag.modal();}
    bool showHints()const override{return !exchangeOpen() || (!exchangeModal() && ui.over.v!=Verb::Select);}
    bool restoreOnExit()const override{return ui.kind==Screen::Trade;}
    void init()override {
        bag.init();
        if(ui.kind==Screen::Inventory && inventoryMember!=-1 && nowMs()-inventoryRequested<900){
            auto group=party();
            for(int n=0;n<int(group.size());++n)if(group[n]->id==inventoryMember){
                bag.owner=n;bag.recipient=n?0:(group.size()>1?1:0);
                break;
            }
        }
        inventoryMember=-1;
        if(exchangeOpen()) {
            bag.focus=1;bag.recipient=0;
            if(ui.kind==Screen::Trade) {
                ui.hide(world::dialogueBackWindow);
                ui.hide(world::getInt(FO_VAR_dialogueWindow));
            }
        }
        itemBackdrop(ui.background);
    }
    void draw()override{paintItems();}
    void tick(DWORD now)override {
        if (ui.kind==Screen::Inventory && int(now-bag.nextTurn)>=0) {
            bag.rotation=(bag.rotation+1)%6;bag.nextTurn=now+560;ui.dirty=true;
        }
    }
    void leave()override{bag=Inventory{};offer.clear();}
    void key(Event e)override {if(exchangeOpen())exchangeKey(e);else itemKey(e);}
    void click(Act a,Event e,bool twice)override {if(exchangeOpen())exchangeClick(a,e,twice);else itemClick(a,e,twice);}
    void scroll(Act a,int n)override {if(exchangeOpen())exchangeScroll(a,n);else itemScroll(a,n);}
    void drag(Act a,Act b,Event e)override{if(exchangeOpen())exchangeDrag(a,b,e);else itemDrag(a,b,e);}
    void close()override{
        if(ui.kind==Screen::Trade)requestAction('t',DIK_T);
        else sfall::TapKey(DIK_ESCAPE);
    }
};
BagView bagView;
} // namespace refit
