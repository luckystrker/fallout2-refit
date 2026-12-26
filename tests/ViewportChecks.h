// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace scene {
using namespace refit;
struct Sample {
    int width,height,uiSize,font;
    Str id;
    bool capture;
    void checkPanel(const Str& name,bool exportView=false)const{
        preview::viewport=id+"-"+name;
        Font f;
        ui.areas.clear();canvas()=ui.background;
        current->draw();
        auto& s=ui.surface;auto& c=canvas();auto& r=s.rect;
        r=current->placement({0,0,c.w,c.h});
        check(r.x>=0 && r.y>=0 && r.w>0 && r.h>0 && r.right()<=width && r.bottom()<=height,"Window placement "+preview::viewport);
        check(!ui.areas.empty(),"At least one action "+preview::viewport);
        check(s.localX(r.x-1)<0 && s.localX(r.right())>=c.w && s.localY(r.y-1)<0 && s.localY(r.bottom())>=c.h,
            "Scaled edges exclude adjacent pixels");
        for(auto& h:ui.areas) {
            Rect b=h.box;
            check(b.x>=0 && b.y>=0 && b.w>0 && b.h>0 && b.right()<=c.w && b.bottom()<=c.h,
                preview::viewport+" hit bounds "+num(int(h.action.v))+" at "+statsPair(b.x,b.y));
            if(!h.enabled)continue;
            auto hit=ui.hit(b.cx(),b.cy());
            if(hit.action!=h.action)continue;
            int x=r.x+(b.cx()*r.w+c.w/2)/c.w;
            int y=r.y+(b.cy()*r.h+c.h/2)/c.h;
            check(ui.hit(s.localX(x),s.localY(y)).action==h.action,
                preview::viewport+" translated click "+num(int(h.action.v))+" at "+statsPair(b.x,b.y));
        }
        if(capture && exportView){
            int pixels=r.w*r.h;
            std::vector<Byte> dest(pixels+128,11);
            c.scaleTo(dest.data()+64,r.w,r.h);
            for(int n=0;n<64;++n)if(dest[n]!=11 || dest[n+pixels+64]!=11)throw std::runtime_error("Scaled image write outside window");
            preview::Bytes copy(dest.begin()+64,dest.end()-64);
            preview::dump(preview::viewport,copy,r.w,r.h);
        }
        preview::viewport.clear();
    }
    void start(Screen screen)const{
        if(current)current->leave();
        beginView(screen,width,height);
    }
    void fieldScreens()const{
        logbook.expanded=false;
        preview::viewport=id+"-hud";friend1->tile=20503;
        enterField(width,height);
        auto examine=[&](Dock dock){
            auto& p=deck.pane[dock];auto& s=p.surface;auto& r=s.rect;
            check(s.ready() && !p.areas.empty(),"Attached field panel "+preview::viewport+" "+num(int(dock)));
            check(r.x>=0 && r.y>=0 && r.right()<=width && r.bottom()<=height,"Field panel fits "+preview::viewport);
            for(auto& h:p.areas){
                auto& b=h.box;
                check(b.x>=0 && b.y>=0 && b.right()<=s.raster.w && b.bottom()<=s.raster.h,
                    "Field action bounds "+preview::viewport);
                if(!h.enabled || p.hit(b.cx(),b.cy()).action!=h.action)continue;
                int x=r.x+(b.cx()*r.w+s.raster.w/2)/s.raster.w;
                int y=r.y+(b.cy()*r.h+s.raster.h/2)/s.raster.h;
                check(p.hit(s.localX(x),s.localY(y)).action==h.action,"Field action after scale "+preview::viewport);
            }
        };
        examine(Dock::Bar);examine(Dock::Crew);examine(Dock::Belt);
        int initialCount=world::num_windows;
        deck.command(ToggleBelt);deck.update(true);examine(Dock::Belt);
        deck.command(ToggleBelt);deck.update(true);examine(Dock::Belt);
        check(int(world::num_windows)==initialCount,"Recycling the rail does not accumulate windows");
        auto rail=deck.pane.box(Dock::Belt);
        check(rail.bottom()<deck.barY() && rail.right()<width,"Belt leaves the edge and instruments free");
        deck.board.tools=true;deck.pane.changed=true;deck.update(true);examine(Dock::Tools);
        deck.foldButtons();deck.pane.changed=true;deck.update(true);
        if(capture)exportPanel(preview::viewport.c_str(),deck.pane[Dock::Bar]);
        preview::viewport=id+"-member";
        deck.crew.member=friend1->id;deck.pane.changed=true;deck.update(true);
        examine(Dock::Member);
        preview::viewport=id+"-orders";deck.crew.close(deck.pane);deck.crew.commandsOpen=true;
        deck.pane.changed=true;deck.update(true);examine(Dock::Orders);
        preview::viewport=id+"-log";deck.crew.close(deck.pane);logbook.expanded=true;
        deck.pane.changed=true;deck.update(true);examine(Dock::Log);
        preview::viewport.clear();logbook.expanded=false;
        leaveField();
    }
    void extraScreens()const{
        start(Screen::Title);checkPanel("menu");
        start(Screen::Guide);
        for(int i=0;i<GuideView::TopicCount;++i){
            guide.section(i);checkPanel("guide-"+num(i));
            guide.offset=100;checkPanel("guide-end-"+num(i));
        }
        world::inven_dude=hero;
        useOn.subject=friend1;useOn.armed=true;
        start(Screen::UseOn);checkPanel("target");
        useOn=UseOn{};
        aimView.target=friend1;
        for(auto& n:aimView.chance)n=73;
        start(Screen::Aim);checkPanel("aim");
        aimView=AimView{};
        game::allowWindows=true;
        DialogChoice lines[30]{};
        sampleTalk(lines);
        auto& talk=conversation;
        check(talk.available(),"Loaded dialogue source");
        start(Screen::Talk);checkPanel("talk",true);
        talk.record=true;checkPanel("talk-history");
        ui.reveal();
        for(auto win:{talk.choices,talk.reply,talk.controls,talk.backdrop})game::win_delete(win);
        clearConversation();game::allowWindows=false;
        current=nullptr;ui=Panel{};world::inven_dude=nullptr;
    }
    void run()const{
        settings.defaults();settings.value[WindowScale]=uiSize;
        settings.value[FontScale]=settings.value[SpeechScale]=font;
        settings.apply();
        world::inven_dude=hero;world::target_stack[0]=chest;
        start(Screen::Inventory);checkPanel("inventory",true);
        bag.twoBags=true;checkPanel("bags");
        bag.twoBags=false;bag.drawer=true;checkPanel("inspector");
        bag.drawer=false;bag.picker=true;checkPanel("recipient");
        bag.picker=false;bag.bind=true;checkPanel("slot-picker");
        start(Screen::Loot);checkPanel("loot");
        world::target_stack[0]=trader;
        start(Screen::Trade);checkPanel("trade",true);
        bag.drawer=true;bag.tradeCard=true;checkPanel("compare");
        world::inven_dude=nullptr;
        start(Screen::Journal);checkPanel("journal",true);
        for(int i=1;i<4;++i){pipView.switchTo(i);checkPanel("pip-"+num(i));}
        start(Screen::Area);localView.full=false;checkPanel("map");
        start(Screen::Map);checkPanel("travel");
        start(Screen::Skills);checkPanel("skills");
        start(Screen::Record);checkPanel("character",true);
        start(Screen::Pause);checkPanel("pause");
        start(Screen::Settings);
        for(int i=0;i<Sections;++i){
            settingsView.collect(i);checkPanel("settings-"+num(i),i==Controls);
            settingsView.moveFocus(100);checkPanel("settings-end-"+num(i));
        }
        saveView.prepare(true,42);start(Screen::Saves);checkPanel("saves",true);
        saveView=SaveView{};current=nullptr;ui=Panel{};
        extraScreens();fieldScreens();
    }
};
void screens(){
    setup();profileData();preview::flags=0;
    world::queue=nullptr;hero->tile=20100;
    world::map_number=54;world::map_elevation=hero->elevation=0;
    world::wmAreaInfoList=0;world::num_windows=1;
    preview::layout.open("layout.tsv");
    check(preview::layout.good(),"Open local text metrics");
    Sample sizes[]={
        {800,480,0,0,"small",true},{800,600,1,4,"large-type",true},
        {1024,768,2,3,"classic",false},{1080,720,0,0,"narrow",false},
        {1280,720,1,4,"wide-type",true},{1440,800,0,0,"regular",false},
        {1920,1080,3,2,"full-hd",false},{2560,1080,4,3,"ultrawide",false},
        {3840,2160,5,4,"uhd",false}};
    for(auto& sample:sizes)sample.run();
    preview::layout.close();
    check(!preview::clippedText,"Clipped or out-of-bounds text in layout.tsv");
    settings.defaults();settings.apply();
}
} // namespace scene
