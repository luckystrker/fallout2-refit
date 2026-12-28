// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace refit {
// Text is read after gdProcessUpdate. Do not resolve message files a second
// time: the game has already applied scripted names, gender and language.
struct DialogChoice {
    int list,line,reaction,procedure,button,y;
    char text[900];
    int bottom;
};
static_assert(sizeof(DialogChoice)==0x3A0,"1.02d reply stride");
Str spokenText(const char* bytes,int number=0){
    if (!bytes)return {};
    Str text(bytes,strnlen(bytes,900));
    while(!text.empty() && Byte(text.back())<33)text.pop_back();
    if(number && !text.empty()){
        Str tag=num(number)+". ";
        if(!text.compare(0,tag.size(),tag))text.erase(0,tag.size());
        else if(Byte(text[0])==0x95)text.erase(0,1);
    }
    auto start=text.find_first_not_of(" \t\r\n");
    return start==Str::npos?Str{}:text.substr(start);
}
struct DialogueLine {Str text; Byte tone=green;};
struct Transcript {
    std::vector<DialogueLine> lines;
    int top=0,rows=1;
    int end()const{return std::max(0,int(lines.size())-rows);}
    void move(int delta){top=limit(top+delta,0,end());}
    void set(Rect r,int step){rows=std::max(1,r.h/step);move(0);}
    void append(const Str& text,int width,Byte tone){
        for(auto& line:wrap(text,width))lines.push_back({line,tone});
    }
    void display(Rect r,int step,int pane) {
        set(r,step);
        auto& c=canvas();
        ui.add(r,{Verb::Scroll,0,pane});
        for(int i=0;i<rows && i+top<int(lines.size());++i){
            auto& line=lines[i+top];
            c.text({r.x,r.y+step*i,r.w,step},line.text,line.tone);
        }
        if(end()>0){
            Rect bar={r.right()+5,r.y,4,rows*step};
            int size=std::max(7,bar.h*rows/int(lines.size()));
            c.fill(bar,ink);
            c.fill({bar.x,bar.y+(bar.h-size)*top/end(),4,size},soft);
        }
    }
};

struct Conversation final:View {
    enum {Trade=-2,Waiting=-1};
    CompanionTactics tactics;
    struct ExchangeLine {Str who,said,answer;};
    std::vector<ExchangeLine> memory;
    std::vector<DialogueLine> answers;
    std::vector<int> offsets;
    Transcript speech,review;
    Str speaker,words;
    bool ally=false,barter=false,record=false,armed=false,skip=false;
    int choice=0,first=0,shown=0,page=0,pending=Waiting;
    int backdrop=-1,controls=-1,reply=-1,choices=-1,actor=-1;
    DWORD refreshed=0;
    Frame live;
    Rect layout()const override{
        // Give longer lines the spare width without forcing the automatic
        // window scale down a step on narrower displays.
        int w=screenW()>=1010?982:792,h=screenH()>=642?604:(screenH()>=556?542:468);
        auto target=placement({0,0,w,h});
        if(target.w>=w){
            int room=(screenW()-16)*w/target.w;
            // Keep each 2x glyph on an integer grid at 150% panel size.
            w=limit(room-room%2,w,1160);
        }
        return {0,0,w,h};
    }
    int source()const override{return backdrop;}
    bool available()const override{
        auto* w=lookup(backdrop);
        return armed && w && w->surface && w->width>=640 && w->height>=224 &&
            lookup(controls) && lookup(reply) && lookup(choices) && !answers.empty();
    }
    bool restoreOnExit()const override{return armed;}
    bool modal()const override{return record || tactics.active;}
    int textScale()const{
        // 2x on the original AAF grid is exact at all automatic panel
        // scales (1x, 1.5x and 2x). Manual choices still take priority.
        int selected=option(SpeechScale);
        return selected?fontSizes[selected]:200;
    }
    int band()const{return limit(canvas().w-550,418,554);}
    Rect wordsBox()const{return {band()+30,66,canvas().w-band()-72,144};}
    Rect optionsBox()const{return {60,286,canvas().w-170,canvas().h-330};}
    Rect historyBox()const{return optionsBox();}
    int leading()const{return fontHeight()+(canvas().h<604?3:4);}
    int gutter()const{return std::max(53,widthOf("[00]")+12);}
    void stage(const Str& statement,const DialogChoice* list,int n,bool empathy){
        words=statement;
        answers.clear();
        for(int i=0;i<n && i<30;i++){
            auto& entry=list[i];
            Str text=spokenText(entry.text,i+1);
            if(text.empty())text=tr("Дальше","Next");
            Byte tone=empathy && entry.reaction==49?soft:empathy && entry.reaction==51?red:green;
            answers.push_back({text,tone});
        }
        speech={};review={};tactics={};record=false;choice=first=0;pending=Waiting;
        ui.dirty=true;
    }
    void arrange(){
        // The script can still have a different font selected when it
        // supplies a new reply. Measure in the same face as draw().
        Font font;
        TextSize scale(textScale());
        int w=wordsBox().w;
        speech.lines.clear();
        speech.append(words,w,green);
        speech.set(wordsBox(),leading());
        offsets.clear();
        review.lines.clear();
        int room=optionsBox().w-gutter();
        for(auto& a:answers){
            offsets.push_back(int(review.lines.size()));
            review.append(a.text,room,a.tone);
            review.lines.push_back({});
        }
        offsets.push_back(int(review.lines.size()));
        page=std::max(1,optionsBox().h/leading());
        shown=std::max(0,int(review.lines.size())-page-1);
        first=limit(first,0,shown);
    }
    void init()override{
        ui.hide(controls);ui.hide(reply);ui.hide(choices);
        auto& c=ui.background;
        c.body({0,0,c.w,c.h});
        c.metal({band(),10,c.w-band()-10,231});
        c.glass({band()+4,46,c.w-band()-19,187});
        // Keep the original greyscale answer panel and its four fasteners.
        Rect body={9,239,c.w-74,c.h-244};
        int xs[]={84,128,514,558},xd[]={body.x,body.x+44,body.right()-44,body.right()};
        int ys[]={0,37,126,157,164,190};
        int yd[]={body.y,body.y+37,body.bottom()-64,body.bottom()-33,body.bottom()-26,body.bottom()};
        for(int i=0;i<3;++i)for(int j=0;j<5;++j)
            c.part(389,{xs[i],ys[j],xs[i+1]-xs[i],ys[j+1]-ys[j]},
                {xd[i],yd[j],xd[i+1]-xd[i],yd[j+1]-yd[j]});
        c.metal({c.w-66,241,57,c.h-249});
        live.width=640;live.height=224;live.data.resize(640*224);
        arrange();capture();
    }
    void capture(){
        auto* w=lookup(backdrop);
        if(!w || !w->surface || w->width<640 || w->height<224 || live.data.size()!=640*224)return;
        // The lips, fidget animation or the actual map are produced by
        // Fallout in the hidden GNW source. Preserve them pixel for pixel.
        for(int y=0;y<224;++y)
            std::memcpy(live.data.data()+y*640,w->surface+y*w->width,640);
        refreshed=nowMs();ui.dirty=true;
    }
    void tick(DWORD now)override{
        if(now-refreshed>=60)capture();
    }
    void changeTactics(){
        if(record || pending!=Waiting || !ally)return;
        if(tactics.active){tactics={};ui.status.clear();return;}
        if(!tactics.open(actor))ui.message(tr("Спутник недоступен","Companion unavailable"));
    }
    void history(){
        ui.status.clear();record=!record;
        if(!record){arrange();return;}
        Font font;
        TextSize scale(textScale());
        auto r=historyBox();
        review={};
        for(auto& entry:memory){
            review.append(entry.who,r.w,brass);
            review.append(entry.said,r.w,green);
            review.append(tr("Вы","You"),r.w,brass);
            review.append(entry.answer,r.w,soft);
            review.lines.push_back({});
        }
        if(memory.empty())review.append(tr("Разговор только начался.","Conversation just started."),r.w,soft);
        review.set(r,leading());
        review.top=review.end();
    }
    void moveTo(int n){
        if(answers.empty() || offsets.size()!=answers.size()+1)return;
        choice=limit(n,0,int(answers.size())-1);
        int start=offsets[choice],end=offsets[choice+1]-1;
        if(end>first+page)first=std::min(start,end-page);
        first=limit(std::min(first,start),0,shown);
    }
    void respond(int n){
        if(pending!=Waiting || modal() || n<0 || n>=int(answers.size()))return;
        choice=n;pending=n;
        clickSound();
    }
    bool confirm(int actualCount){
        if(pending<0 || pending>=actualCount || actualCount!=int(answers.size()))return false;
        memory.push_back({speaker,words,answers[pending].text});
        return true;
    }
    void scroll(Act a,int n)override{
        if(tactics.active){tactics.key(actor,n>0?DIK_DOWN:DIK_UP);return;}
        if(a.pane==1){speech.move(n*2);return;}
        if(record){review.move(n*2);return;}
        first=limit(first+n*2,0,shown);
        if(offsets.size()!=answers.size()+1 || answers.empty())return;
        while(choice+1<int(answers.size()) && offsets[choice+1]-1<=first)choice++;
        while(choice>0 && offsets[choice]>=first+page)choice--;
    }
    void talkTrade(){
        if(record || pending!=Waiting)return;
        if(barter)pending=Trade;
        else ui.message(ally?tr("Нельзя передать вещи этому спутнику.","Cannot give items to this companion."):tr("Собеседник не торгует.","This character will not trade."));
    }
    void key(Event e)override{
        if(e.code==DIK_T && ally && !record){changeTactics();return;}
        if(tactics.active){
            if(e.code==DIK_B)talkTrade();
            else tactics.key(actor,e.code);
            return;
        }
        if(e.code==DIK_R || (record && e.code==DIK_ESCAPE)){history();return;}
        bool up=e.code==DIK_UP || e.code==DIK_PRIOR;
        if(e.code==DIK_PRIOR || e.code==DIK_NEXT || e.code==DIK_SPACE){
            auto& t=record?review:speech;
            t.move((up?-1:1)*std::max(1,t.rows-1));return;
        }
        if(e.code==DIK_UP || e.code==DIK_DOWN){
            if(record)review.move(up?-1:1);
            else moveTo(choice+(up?-1:1));
        }
        if(record)return;
        if(e.code==DIK_B)talkTrade();
        if(e.code==DIK_RETURN)respond(choice);
        if(e.code>=DIK_1 && e.code<=DIK_9 && !e.ctrl && !e.alt)respond(e.code-DIK_1);
        if(e.code==DIK_ESCAPE)ui.message(tr("Для выхода выберите ответ собеседнику.","Choose a reply to leave the conversation."));
    }
    void click(Act a,Event e,bool)override{
        if(e.code==1 && tactics.active){tactics.back();return;}
        if(e.code!=0)return;
        if(a.v==Verb::Order){changeTactics();return;}
        if(a.v==Verb::Deal){talkTrade();return;}
        if(tactics.active){
            if(a.v==Verb::Back)tactics.back();
            else tactics.apply(actor,a);
            return;
        }
        if(a.v==Verb::History)history();
        if(a.v==Verb::Select)respond(a.n);
        if(a.v==Verb::Prev || a.v==Verb::Next)scroll(a,a.v==Verb::Prev?-1:1);
    }
    void showAnswers(Rect r,int step) {
        auto& c=canvas();
        ui.add(r,{Verb::Scroll});
        int indent=gutter();
        for(int i=0;i<int(answers.size());++i){
            int start=offsets[i],end=offsets[i+1]-1;
            int a=std::max(first,start),b=std::min(end,first+page);
            if(a>=b)continue;
            Rect box={r.x-4,r.y+(a-first)*step-1,r.w+8,(b-a)*step+2};
            Act pick={Verb::Select,i};
            currentRow(box,choice==i,ui.over==pick);
            c.text({r.x,box.y+1,indent-9,step},a==start?Str("[")+num(i+1)+"]":"...",brass,1);
            for(int y=a;y<b;++y){
                auto& line=review.lines[y];
                c.text({r.x+indent,r.y+(y-first)*step,r.w-indent,step},line.text,line.tone);
            }
            ui.add(box,pick);
        }
    }
    void draw()override{
        auto& c=canvas();
        int x=band(),w=c.w-x-27;
        int edge=(x-10-388)/2;
        if(edge<44)c.patch(live,{126-edge,0,edge,224},{10,12,edge,224});
        else c.patch(live,{0,0,126,224},{10,12,edge,224});
        c.patch(live,{126,0,388,224},{10+edge,12,388,224});
        c.patch(live,{514,0,edge<44?edge:126,224},{10+edge+388,12,edge,224});
        c.rim({9,11,x-8,226},black,ash);
        ui.header({x+6,14,w+4,32},speaker);
        if(tactics.active){
            if(auto* who=CompanionTactics::member(actor)){
                tactics.draw(who,wordsBox());
                int unit=(c.w-172)/4;
                ui.push({50+unit*3,246,unit-3,28},{Verb::Deal},tr("Обмен  [B]","Trade  [B]"),{},barter);
                return;
            }
            tactics={};ui.message(tr("Спутник недоступен","Companion unavailable"));
        }
        {
            TextSize scale(textScale());
            speech.display(wordsBox(),leading(),1);
            if(record)review.display(historyBox(),leading(),0);
            else showAnswers(optionsBox(),leading());
        }
        {
            TextSize trim(100);
            int right=c.w-74;
            int col=x+14;
            if(speech.end()>0){
                ui.keycap({col,214,38,24},{Verb::Prev,0,1},"<",tr("Листать реплику назад","Previous part"),false,speech.top>0);
                ui.keycap({x+w-34,214,38,24},{Verb::Next,0,1},">",tr("Листать реплику дальше","Next part"),false,speech.top<speech.end());
                c.text({col+43,215,w-98,21},statsPair(speech.top+speech.rows,int(speech.lines.size())),brass,1);
            }
            ui.keycap({50,246,164,28},{Verb::History},record?tr("К ответам","Replies"):tr("История  [R]","History  [R]"),{},record);
            if(ally && !record)ui.keycap({219,246,142,28},{Verb::Order},tr("Тактика  [T]","Tactics  [T]"));
            if(!record)ui.push({right-231,245,202,30},{Verb::Deal},ally?tr("Обмен  [B]","Trade  [B]"):tr("Торговля  [B]","Barter  [B]"),barter?"":tr("Недоступно у собеседника","Unavailable for this character"),barter);
            int offset=record?review.top:first,max=record?review.end():shown;
            ui.keycap({c.w-58,255,39,34},{Verb::Prev},"^",tr("Прокрутить вверх","Scroll up"),false,offset>0);
            ui.keycap({c.w-58,c.h-58,39,34},{Verb::Next},"v",tr("Прокрутить вниз","Scroll down"),false,offset<max);
            Rect rail={c.w-44,299,11,c.h-369};
            c.slit(rail);c.fill({rail.x+3,rail.y+3,5,rail.h-6},black);
            int y=rail.y+(rail.h-27)*offset/std::max(1,max);
            c.plate({rail.cx()-16,y,32,27});
            c.slit({c.w/2-191,c.h-41,322,27});
            c.text({66,c.h-38,c.w-192,22},!ui.status.empty()?ui.status:record?
                tr("История разговора","Dialogue history"):tr("Ответы     ","Replies     ")+statsPair(choice+1,int(answers.size())),ui.status.empty()?sand:amber,1,true);
        }
    }
};
Conversation conversation;
} // namespace refit
