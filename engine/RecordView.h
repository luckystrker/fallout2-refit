// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace refit {
struct RecordView final:View {
    using Tab=PlayerFile;
    using Card=CharacterCard;
    PlayerFile file;
    bool armed=false,skip=false,changed=false,redraw=false;
    int original=-1,command=-1,train=-1;
    int tab=0,selected=0,top=0,primary=-1,detail=0,description=0;
    int listCount=1,detailLimit=0,descriptionLimit=0;
    int initialSkills[18]={};
    Rect layout()const override{return {0,0,screenW()>=1070?1056:792,screenH()>=620?604:screenH()>=546?536:470};}
    int source()const override{return original;}
    bool available()const override{return armed && player() && lookup(original);}
    bool restoreOnExit()const override{return true;}
    bool modal()const override{return changed;}
    int left()const{return canvas().w>900?250:204;}
    int right()const{return canvas().w>900?642:494;}
    int count()const{return int(file.groups[tab].size());}
    Card* picked(){
        if(primary>=0 && primary<7)return &file.special[primary];
        return selected>=0 && selected<count()?&file.groups[tab][selected]:nullptr;
    }
    int dialX()const{return canvas().w>900?60:25;}
    int bottom()const{return canvas().h-53;}
    Rect listBox()const{return {left()+15,120,right()-left()-31,bottom()-161};}
    Rect paper()const{return {right()+2,49,canvas().w-right()-13,canvas().h>500?228:191};}
    Rect ledger()const{return {right()+2,paper().bottom()+3,canvas().w-right()-13,bottom()-paper().bottom()-5};}
    void reload(){
        file.load();redraw=false;ui.dirty=true;changed=false;
        for(int n=0;n<18;++n)if(game::skill_level(file.who,n)>initialSkills[n])changed=true;
    }
    void init()override{
        auto& c=ui.background;
        c.body({0,0,c.w,c.h});
        c.metal({8,47,left()-9,bottom()-46});
        c.panel(177,{12,353,317,123},{left(),105,right()-left(),bottom()-105},18,11,false);
        for(int i=0;i<7;++i){
            int trim=60-dialX();
            // This FRM includes initials in the language of its art pack.
            // On a language switch keep the dials, stamp the initials anew.
            int crop=uiEnglish || gameEnglish?std::max(38,trim):trim;
            c.part(177,{12+crop,32+i*33,82-crop,33},{13+crop-trim,55+i*33,82-crop,33});
            if(!trim && crop){
                constexpr Captions<7> initials={{Phrase{"СЛ","ST"},Phrase{"ВС","PE"},Phrase{"ВН","EN"},
                    Phrase{"ВЗ","CH"},Phrase{"ИН","IN"},Phrase{"ЛВ","AG"},Phrase{"УД","LK"}}};
                Font font(103);TextSize normal(100);
                c.text({15,55+33*i,36,33},initials[i],brass,1,true);
            }
            c.slit({95-trim,59+i*33,left()-105+trim,25});
        }
        c.panel(177,{12,353,317,123},{13,289,left()-21,bottom()-297},14,9,false);
        c.panel(86,{261,9,308,199},paper(),19,16,false);
        c.panel(177,{172,31,159,133},ledger(),17,16,false);
        file.load();
        for(int i=0;i<18;++i)initialSkills[i]=game::skill_level(file.who,i);
        selected=top=tab=description=detail=0;primary=-1;changed=false;command=train=-1;
    }
    void go(int index,bool keep=false){
        if(!keep)primary=-1;
        selected=limit(index,0,std::max(0,count()-1));
        top=limit(top,std::max(0,selected-listCount+1),selected);
        top=std::min(top,std::max(0,count()-listCount));
        detail=description=0;
    }
    void openTab(int index){
        tab=limit(index,0,int(Tab::SectionCount)-1);
        go(0);
    }
    int price(int n)const{return int(game::skillLevelCost(game::skill_level(file.who,n)));}
    bool canTrain(int n,bool plus)const{
        if(!file.isPlayer || tab!=Tab::SkillsList || primary>=0 || n<0 || n>=18)return false;
        int value=game::skill_level(file.who,n);
        return plus?value<300 && file.points>=price(n):value>initialSkills[n];
    }
    void pressNative(int code,int skill=-1){
        if(command!=-1)return;
        train=skill;command=code;
    }
    void learn(bool plus){
        if(canTrain(selected,plus))pressNative(plus?'+':'-',selected);
        else ui.message(plus?tr("Не хватает очков или достигнут предел.","Not enough points or limit reached."):tr("Вернуть можно только вложенные сейчас очки.","You can only refund points spent here."));
    }
    void close()override{pressNative(502);}
    void scroll(Act hit,int delta)override{
        if(hit.pane==1)detail=limit(detail+delta,0,detailLimit);
        else if(hit.pane==2)description=limit(description+delta,0,descriptionLimit);
        else{
            top=limit(top+delta*2,0,std::max(0,count()-listCount));
            int now=limit(selected,top,top+listCount-1);
            if(now!=selected)go(now,true);
        }
    }
    void key(Event e)override{
        int k=e.code;
        int keyId=keys.find(chord(k,e.ctrl,e.shift,e.alt));
        if(k==DIK_ESCAPE)closeScreen();
        else if(changed && keyId>=Bag && keyId<=Wait){
            ui.message(tr("Сначала подтвердите или отмените изменения.","Apply or discard your changes first."));
        }
        else if(k==DIK_RETURN || k==DIK_D)pressNative(500);
        else if(k==DIK_P && e.ctrl)pressNative(501);
        else if(k==DIK_TAB && e.ctrl)openTab((tab+(e.shift?Tab::SectionCount-1:1))%Tab::SectionCount);
        else if(k==DIK_UP || k==DIK_DOWN){
            int step=k==DIK_UP?-1:1;
            if(primary>=0){primary=limit(primary+step,0,6);detail=description=0;}
            else go(selected+step);
        }else if(k==DIK_PRIOR || k==DIK_NEXT)go(selected+(k==DIK_PRIOR?-1:1)*listCount);
        else if(k==DIK_LEFT || k==DIK_RIGHT || k==DIK_EQUALS || k==DIK_MINUS || k==DIK_ADD || k==DIK_SUBTRACT){
            if(tab!=Tab::SkillsList || primary>=0)return;
            learn(k==DIK_RIGHT || k==DIK_EQUALS || k==DIK_ADD);
        }
    }
    void click(Act a,Event e,bool)override{
        if(e.code!=0)return;
        switch(a.v){
        case Verb::Group:openTab(a.n);break;
        case Verb::Select:go(a.n);break;
        case Verb::Display:primary=a.n;detail=description=0;break;
        case Verb::Plus:learn(true);break;
        case Verb::Minus:learn(false);break;
        case Verb::Next:case Verb::Prev:
            if(a.pane)scroll(a,a.v==Verb::Next?1:-1);
            else go(selected+(a.v==Verb::Next?1:-1)*listCount);
            break;
        case Verb::Confirm:pressNative(500);break;
        case Verb::Button:pressNative(501);break;
        default:break;
        }
    }
    void head(){
        auto& c=canvas();int w=c.w;
        ui.header({12,10,left()+42,34},file.title);
        int x=left()+57;
        int lvl=116;
        c.slit({x,12,lvl,30});
        c.text({x+5,12,lvl-10,30},tr("Уровень  ","Level  ")+num(file.level),brass,1);
        x+=lvl+4;
        int totals=166;
        int line=w-x-19-totals;
        c.slit({x,12,line,30});
        Str exp=tr("Опыт   ","Experience   ")+num(file.xp)+(file.nextLevel>0?" / "+num(file.nextLevel):"");
        c.text({x+8,13,line-16,26},exp,green,1);
        if(file.nextLevel>0)c.fill({x+7,37,int(int64_t(line-14)*limit(file.xp,0,file.nextLevel)/file.nextLevel),2},soft);
        c.plate({w-13-totals,11,totals,32});
        Str points=tr("Очки навыков   ","Skill points   ")+num(file.points);
        if(widthOf(points)>totals-12)points=tr("Очки   ","Points   ")+num(file.points);
        c.text({w-7-totals,12,totals-12,30},points,file.points?cream:brass,1,true);
    }
    void summary(){
        auto& c=canvas();
        for(int i=0;i<7;++i){
            auto& s=file.special[i];
            int y=55+33*i;
            auto a=Act{Verb::Display,i};
            Rect row={15,y,left()-24,32};
            if(primary==i || ui.over==a)c.rim(row,primary==i?brass:soft,primary==i?brass:faint);
            int n=limit(stat(file.who,i),0,99);
            c.part(170,{(n/10)*14,0,14,24},{dialX(),y+4,14,24});
            c.part(170,{(n%10)*14,0,14,24},{dialX()+14,y+4,14,24});
            int delta=n-game::stat_get_base_direct(file.who,i);
            int width=left()-57-dialX();
            {TextSize scale(std::min({textPercent,110,std::max(100,width*100/std::max(1,rawWidth(s.title)))}));
             c.text({dialX()+41,y+3,width,25},s.title,delta<0?red:delta>0?cream:green,1);}
            ui.add(row,a,s.title+(delta?"   "+signedAmount(delta):""));
        }
        int y=300,h=bottom()-318,x=27,w=left()-53;
        auto* p=file.who;
        auto info=[&](int index,Str label,Str value,bool alert=false){
            int row=h/6;
            int digits=std::min(w*3/5,widthOf(value)+2);
            c.text({x,y+row*index,w-digits-2,row},label,soft);
            c.text({x+w-digits,y+row*index,digits,row},value,alert?red:green,2);
        };
        TextSize trim(std::min(textPercent,110));
        info(0,tr("Здоровье","Health"),statsPair(p->critter.health,stat(p,7)),p->critter.health<stat(p,7)/3);
        info(1,tr("Броня","Armor"),num(stat(p,9)));
        info(2,tr("Очки действия","Action Points"),num(stat(p,8)),spare(p)<0);
        info(3,tr("Вес","Weight"),statsPair(burden(p),stat(p,12)),spare(p)<0);
        info(4,tr("Яд","Poison"),num(p->critter.poison),p->critter.poison>0);
        info(5,tr("Радиация","Radiation"),num(p->critter.rads),p->critter.rads>=100);
        ui.add({x,y,w,h},{Verb::Group,Tab::Effects},tr("Показать действующие эффекты","Show current effects"));
    }
    void list(){
        auto& c=canvas();
        const char* captions[]={tr("Навыки","Skills"),tr("Параметры","Stats"),tr("Способности","Perks"),tr("Эффекты","Effects"),tr("Репутация","Reputation"),tr("Победы","Kills")};
        {TextSize labels(std::min(110,textPercent));
        for(int i=0;i<Tab::SectionCount;i++){
            int cell=(right()-left()-3)/3;
            ui.keycap({left()+1+cell*(i%3),49+28*(i/3),cell-1,27},{Verb::Group,i},captions[i],{},tab==i && primary<0);
        }}
        auto r=listBox();int step=std::max({18,fontHeight()+5,r.h/18});
        listCount=std::max(1,r.h/step);
        top=limit(top,0,std::max(0,count()-listCount));
        ui.add(r,{Verb::Scroll});
        if(!count()){
            c.text({r.x,r.cy()-20,r.w,40},tab==Tab::Effects?tr("Нет активных эффектов","No active effects"):tab==Tab::Kills?tr("Нет побед","No kills"):tr("Нет записей","No records"),soft,1);
        }
        for(int i=top;i<std::min(count(),top+listCount);++i){
            auto& line=file.groups[tab][i];
            Rect row={r.x+2,r.y+(i-top)*step,r.w-4,step};
            Act pick={Verb::Select,i};
            currentRow(row,primary<0 && selected==i,ui.over==pick);
            int digits=std::min(row.w/2,widthOf(line.amount)+4);
            c.text({row.x+6,row.y,row.w-18-digits,step},line.title,line.tint);
            c.text({row.right()-digits-7,row.y,digits,step},line.amount,line.tint,2);
            ui.add(row,pick,widthOf(line.title)>row.w-18-digits?line.title:"");
        }
        TextSize trim(100);
        int y=bottom()-39;
        tubeKey({r.x+4,y,29,25},{Verb::Prev},"<",false,tr("Предыдущая страница","Previous page"),top>0);
        tubeKey({r.right()-34,y,29,25},{Verb::Next},">",false,tr("Следующая страница","Next page"),top+listCount<count());
        if(tab==Tab::SkillsList && primary<0 && file.isPlayer){
            int n=selected;
            ui.keycap({r.x+36,y-1,33,27},{Verb::Minus},"-",tr("Вернуть вложенные сейчас очки","Refund points spent here"),false,canTrain(n,false));
            ui.keycap({r.right()-70,y-1,33,27},{Verb::Plus},"+",tr("Повысить навык","Raise skill"),false,canTrain(n,true));
            Str value=game::skill_level(file.who,n)>=300?tr("Предел","Limit"):tr("Цена   ","Cost   ")+num(price(n));
            c.text({r.x+70,y,r.w-140,24},value,brass,1);
        }else c.text({r.x+38,y,r.w-76,24},count()?statsPair(selected+1,count()):"",olive,1);
    }
    void drawPaper(Card& data){
        auto& c=canvas();auto r=paper().inner(15);
        int h=std::min(88,r.h/2),image=std::min(120,r.w*2/5);
        if(data.picture>=0)c.fit((10<<24)|data.picture,{r.right()-image,r.y,image,h},115);
        else image=0;
        int w=r.w-image-5;
        TextSize trim(std::min(textPercent,125));
        {
        Font titleFont(103);
        TextSize titleSize(100);
        auto title=wrap(data.title,w);
        int y=r.y+3;
        for(int i=0;i<std::min(3,int(title.size()));++i){
            c.text({r.x+4,y,w,fontHeight()+3},title[i],black);y+=fontHeight()+3;
        }
        if(y+fontHeight()+2<=r.y+h)c.text({r.x+4,y,w,fontHeight()+2},data.amount,black);
        }
        c.fill({r.x+2,r.y+h+2,r.w-4,2},black);
        Rect article={r.x+4,r.y+h+12,r.w-11,r.h-h-14};
        int step=fontHeight()+3;
        auto lines=wrap(data.explanation,article.w-3);
        descriptionLimit=std::max(0,int(lines.size())-article.h/step);
        description=limit(description,0,descriptionLimit);
        article.w-=3;
        c.paragraph(article,data.explanation,black,description,step);
        ui.add(r,{Verb::Scroll,0,2});
        if(descriptionLimit){
            c.fill({r.right()-4,article.y,2,article.h},ash);
            c.fill({r.right()-5,article.y+(article.h-9)*description/descriptionLimit,4,9},black);
        }
    }
    void breakdown(Card& data){
        auto& c=canvas();auto r=ledger().inner(19);
        int step=fontHeight()+6;
        int rows=std::max(1,(r.h-27)/step);
        detailLimit=std::max(0,int(data.facts.size())-rows);
        detail=limit(detail,0,detailLimit);
        c.text({r.x+35,r.y,r.w-70,20},data.kind==Card::Effect?tr("Состояние","Status"):tr("Подробности","Details"),brass,1);
        c.fill({r.x,r.y+22,r.w,1},olive);
        ui.add(r,{Verb::Scroll,0,1});
        if(detailLimit){
            tubeKey({r.x,r.y-3,29,23},{Verb::Prev,0,1},"<",false,tr("Строкой выше","Previous row"),detail>0);
            tubeKey({r.right()-29,r.y-3,29,23},{Verb::Next,0,1},">",false,tr("Строкой ниже","Next row"),detail<detailLimit);
        }
        if(data.facts.empty()){
            if(data.kind==Card::Trait){
                Str subject=unsigned(data.id)<fo::TRAIT_count?startingTraits[data.id].area():data.title;
                c.text({r.x,r.y+30,r.w,step},tr("На что влияет","Affects"),olive,1);
                c.text({r.x,r.y+30+step,r.w,step},subject,green,1,true);
            }else{
                Str subject=data.kind==Card::Perk?tr("Способность","Perk"):data.kind==Card::Kill?tr("Побед","Kills"):data.title;
                c.text({r.x,r.y+30,r.w,step},subject,green,1);
                c.text({r.x,r.y+30+step,r.w,step},data.amount,soft,1);
            }
        }
        for(int i=detail;i<std::min(int(data.facts.size()),detail+rows);++i){
            auto& l=data.facts[i];int y=r.y+27+step*(i-detail);
            int n=std::min(widthOf(l.number)+6,r.w*2/3);
            c.text({r.x,y,r.w-n-5,step},l.text,l.tone);
            c.text({r.right()-n,y,n,step},l.number,l.tone,2);
            if(widthOf(l.text)>r.w-n-5 || widthOf(l.number)>n)
                ui.add({r.x,y,r.w,step},{Verb::Scroll,i+1,1},l.text+"   "+l.number);
        }
    }
    void draw()override{
        head();summary();list();
        auto& c=canvas();
        if(auto* data=picked()){drawPaper(*data);breakdown(*data);}
        else{
            auto r=paper().inner(18);
            c.fit((10<<24)|(tab==Tab::Effects?34:46),{r.cx()-67,r.cy()-63,134,104},130);
            c.text({r.x,r.cy()+41,r.w,23},tab==Tab::Effects?tr("Нет активных эффектов","No active effects"):tr("Нет записей","No records"),black,1);
            c.text(ledger().inner(19),tr("Нет записей","No records"),olive,1);
        }
        int y=bottom()+6;
        ui.push({14,y,137,33},{Verb::Button},tr("Печать","Print"),tr("Сохранить характеристики в текстовый файл   Ctrl+P","Save character sheet to a text file   Ctrl+P"));
        ui.push({c.w-294,y,132,33},{Verb::Close},tr("Отмена","Cancel"),tr("Выйти без изменений   Esc","Discard and exit   Esc"));
        ui.push({c.w-158,y,144,33},{Verb::Confirm},tr("Готово","Done"),tr("Применить изменения   Enter","Apply changes   Enter"));
        Rect status={154,y+2,c.w-451,29};
        c.slit(status);
        Str message=!ui.status.empty()?ui.status:changed?tr("Есть изменения навыков","Unsaved skill changes"):injuries(file.who);
        if(message.empty())message=tr("Возраст   ","Age   ")+num(stat(file.who,33))+"     /     "+(stat(file.who,34)?Str(tr("Женщина","Female")):Str(tr("Мужчина","Male")));
        c.text(status.inner(4),message,ui.status.empty() && !changed?green:brass,1);
    }
};
RecordView recordView;
} // namespace refit
