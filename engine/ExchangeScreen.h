// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace refit {
constexpr int stockX[]={18,748};
constexpr int centerX=376;
constexpr int inspectOffset=398-770;
void exchangeBackdrop(Canvas& c) {
    c.reset(invW,invH); c.body({0,0,invW,invH});
    for(int x:stockX) {
        c.metal({x,17,350,447});
        c.glass({x+7,139,336,317});
    }
    c.metal({centerX,17,364,447});
    c.metal({18,469,1080,47});
    if (trading()) {
        c.glass({386,55,344,139});
        c.glass({386,197,344,139});
    } else c.glass({398,55,320,292});
    for(int x:{368,740}) {
        c.part(114,{160,158,7,142},{x,47,7,390},false,true);
        c.screw(x-3,22);c.screw(x-3,445);
    }
}
void drawOfferTray(int side) {
    auto& c=canvas();
    int pane=side+2,y=side?197:55;
    Rect screen{386,y,344,139};
    auto& list=bag.list[pane];
    ui.add(screen,{Verb::Scroll,0,pane},tr("Перетащите сюда товар. Двойной щелчок возвращает предмет","Drag items here. Double-click an item to return it"));
    c.text({405,y+14,169,16},side?tr("ПОЛУЧАЕМ","GETTING"):tr("ОТДАЁМ","GIVING"),sand);
    c.text({561,y+14,148,16},"$"+num(side?offer.rightValue():offer.leftValue()),green,2);
    c.line(405,y+31,708,y+31,88,true);
    if (list.rows.empty()) c.text({404,y+42,306,42},tr("Нет товаров","No goods"),olive,1);
    for(int j=0;j<offerRows && j+list.start<int(list.rows.size());++j) {
        int i=list.start+j;
        const Row& r=list.rows[i];
        Rect row{404,y+32+j*19,int(list.rows.size())>offerRows?298:307,19};
        Act a{Verb::Select,i,pane};
        bool selected=bag.focus==pane && list.cursor==i;
        if (selected || ui.over==a) c.fill(row,selected?94:95);
        itemIcon(r,{405,row.y,32,18});
        c.text({440,row.y,173,18},r.title,selected?green:soft);
        c.text({613,row.y,38,18},"x"+num(r.qty),cream,2);
        c.text({653,row.y,row.right()-654,18},"$"+num(r.totalPrice()),sand,2);
        ui.add(row,a,nameOf(r.bag)+"   "+r.title+tr("   ПКМ: убрать","   Right-click to remove"));
    }
    int n=int(list.rows.size());
    if(n>offerRows)stockRail({702,y+32,11,76},pane,offerRows);
    int pay=std::max(0,side?-offer.cash:offer.cash);
    c.text({407,y+109,158,16},tr("Деньги   $","Cash   $")+num(pay),pay?green:olive);
    c.text({564,y+109,142,16},n>offerRows?statsPair(list.start+1,n):tr("Цена стопки","Stack price"),olive,2);
    ui.add({404,y+109,300,17},{Verb::Payment,side},tr("Указать сумму вручную","Enter an amount"));
}
void exchangeComparison(Rect box,const Row& current,Obj* receiver,bool shortName){
    if(current.it && current.kind==weapon){
        Str side=bag.hand==1?(shortName?tr("Правая","Right"):tr("Правая рука","Right hand")):
            (shortName?tr("Левая","Left"):tr("Левая рука","Left hand"));
        ui.keycap(box,{Verb::Hand},side,tr("Выбрать руку для сравнения","Select a hand for comparison"));
        return;
    }
    auto& c=canvas();
    c.slit(box);
    c.text(box.inner(4),current.it && current.kind==armor?tr("Броня","Armor"):nameOf(receiver),sand,1,true);
}
void drawTerms() {
    auto& c=canvas();
    if(bag.tradeCard) {
        ui.keycap({387,25,104,26},{Verb::Compare},tr("К сделке","Summary"),tr("Показать обе стороны сделки","Show both sides of the trade"));
        exchangeComparison({493,25,120,26},bag.selected(),bag.receiver(),true);
        ui.keycap({615,25,113,26},{Verb::Transfer},bag.focus>=2?tr("Убрать","Remove"):tr("Отложить","Add item"),tr("Перенести выбранную вещь. Ctrl: часть, Shift: всё","Move selected item. Ctrl for quantity, Shift for all"),false,bag.selected().it);
    } else {
        ui.header({387,25,141,26},tr("Торговля","Barter"));
        ui.keycap({531,25,78,26},{Verb::Compare},tr("Осмотр","Inspect"),tr("Закрепить сравнение выбранной вещи","Pin the selected item for comparison"));
        ui.keycap({611,25,117,26},{Verb::SellAll},tr("Продать хлам","Sell junk"),tr("Положить в предложение отмеченные вещи отряда","Offer the party's marked items"));
    }
    bool hover=offer.empty() && !bag.tradeCard && ui.over.v==Verb::Select && ui.over.pane<2 && !ui.dragging && !bag.quantity &&
        !offer.amount && !offer.capacity && !offer.warning && !bag.popup && !bag.details &&
        nowMs()-ui.lastHover>=DWORD(tooltipDelay) && unsigned(ui.over.n)<bag.list[ui.over.pane].rows.size();
    if(bag.tradeCard || hover){
        c.metal({382,53,352,287});
        c.glass({398,53,320,286});
        inspect(hover?bag.list[ui.over.pane].rows[ui.over.n]:bag.selected(),bag.receiver(),inspectOffset);
    }else{
        drawOfferTray(0);drawOfferTray(1);
    }
    int diff=offer.delta();
    c.slit({387,341,342,29});
    Str d=diff>0?tr("Потеря  $","Loss  $")+num(diff):diff<0?tr("Не хватает  $","Short  $")+num(-diff):tr("Разница  $0","Even  $0");
    c.text({396,341,324,29},d,diff?amber:green,1);
    ui.keycap({387,374,109,27},{Verb::CashAuto},offer.automatic?tr("Авто","Auto"):tr("Вручную","Manual"),tr("Автоматически выровнять деньгами","Balance the offer with cash"),offer.automatic);
    ui.keycap({499,374,112,27},{Verb::Payment,0},tr("Мы  $","Pay  $")+num(std::max(offer.cash,0)),tr("Установить доплату от отряда","Set the party's payment"));
    ui.keycap({614,374,115,27},{Verb::Payment,1},tr("Нам  $","Get  $")+num(std::max(-offer.cash,0)),tr("Сколько денег получить","Set the cash to receive"));
    Rect owner{387,406,342,23};
    Str receiving=tr("Кому: ","To ")+nameOf(bag.receiver())+tr("   Свободно: ","   Free ")+num(spare(bag.receiver()));
    if(multipleOwners())ui.keycap(owner,{Verb::Recipient,1},receiving,tr("Выбрать получателя покупки","Choose who gets the purchase"));
    else {c.slit(owner);c.text(owner.inner(3),receiving,soft,1,true);}
    ui.push({387,431,168,25},{Verb::Deal},tr("Обменять","Trade"),tr("Принять это предложение","Accept this offer"),!offer.empty());
    ui.keycap({558,431,171,25},{Verb::EmptyTray},tr("Сбросить","Clear"),tr("Убрать все товары и доплаты","Remove all items and cash"));
    if (hover || bag.tradeCard) {
        c.slit({387,341,342,29});
        c.text({396,341,324,29},"$"+num(offer.leftValue())+"   /   $"+num(offer.rightValue())+"     "+d,diff?amber:green,1);
    }
}
// The highlighted side determines the direction. A teammate in the
// right column is a destination too, and cannot also own the left column.
Obj* transferTarget() {
    return bag.focus?bag.list[0].resolve(bag.who()):lootSource();
}
Str takeRecipient(){
    auto* who=bag.who();
    return tr("Кому  ","To  ")+nameOf(who)+tr("    Свободно ","    Free ")+num(spare(who));
}
Str takeHint(){
    return takeRecipient()+tr("    Взять всё отсюда, независимо от фильтра","    Take everything here, ignoring filters");
}
Str transferSummary(bool compact) {
    auto* dest=transferTarget();
    auto item=bag.selected();
    Str name=nameOf(dest);
    if(name.empty())name=bag.focus?nameOf(bag.who()):tr("Контейнер","Container");
    Str line;
    if(bag.focus)line=tr("<  Забрать    ","<  Take    ")+name;
    else if(dest && isMember(dest))line=tr("Отдать  >    ","Give  >    ")+name;
    else line=tr("Положить  >    ","Store  >    ")+name;
    if(!compact && item.it && item.weight)line+=tr("    Вес стопки ","    Stack weight ")+num(item.weight*item.qty);
    if(dest && isMember(dest))line+=tr("    Свободно ","    Free ")+num(spare(dest));
    return line;
}
void drawLootInfo() {
    auto& c=canvas();
    auto selected=bag.selected();
    ui.header({387,25,181,26},ui.kind==Screen::Loot?tr("Обыск","Loot"):tr("Обмен","Exchange"));
    Row current=selected;
    if (!ui.dragging && !bag.quantity && ui.over.v==Verb::Select && ui.over.pane<2 &&
        unsigned(ui.over.n)<bag.list[ui.over.pane].rows.size()) current=bag.list[ui.over.pane].rows[ui.over.n];
    if(multipleOwners() && (!current.it || current.kind!=weapon))
        ui.keycap({572,25,155,26},{Verb::Owner},tr("Кому  ","To  ")+nameOf(bag.who()),
            tr("Выбрать, кто забирает добычу","Choose who takes the loot"));
    else exchangeComparison({572,25,155,26},current,bag.who(),false);
    inspect(current,bag.who(),inspectOffset);
    Str caption=bag.focus?tr("<  Забрать","<  Take"):isMember(contact())?tr("Отдать  >","Give  >"):tr("Положить  >","Store  >");
    ui.keycap({386,352,169,29},{Verb::Transfer},caption,tr("Один предмет. Shift: всё. Ctrl: часть.","One item. Shift for all, Ctrl for quantity."),false,selected.it);
    ui.keycap({558,352,171,29},{Verb::Quantity},tr("Количество","Quantity"),tr("Сколько единиц переложить","How many to transfer"),false,selected.it && selected.qty>1);
    ui.keycap({386,385,169,29},{Verb::Mark},tr("На продажу","For sale"),tr("Пометить стопку","Mark stack"),selected.junk,selected.it && !selected.protectedItem);
    ui.keycap({558,385,171,29},{Verb::Pin},selected.fav?tr("В избранном","Favorite"):tr("Избранное","Favorites"),tr("Запомнить тип предмета","Keep this item type in favorites"),selected.fav,selected.it);
    bool alternate=multipleOwners();
    if(alternate)ui.keycap({386,418,169,30},{Verb::PassTo},tr("Передать...","Give to..."),tr("Напрямую другому участнику отряда","Give directly to another party member"),false,hasDestination(selected));
    ui.push(alternate?Rect{558,418,171,30}:Rect{386,418,343,30},{Verb::TakeAll},tr("Забрать всё","Take all"),takeHint(),lootAvailable());
}
void drawExchangeModal() {
    auto& c=canvas();
    if (bag.quantity || bag.details || ui.dragging) {drawItemModal();return;}
    if (!offer.warning && !offer.capacity && !offer.amount && !bag.popup) return;
    ui.areas.clear();ui.add({0,0,c.w,c.h},{Verb::Cancel});
    if (bag.popup) {
        auto r=bag.selected();
        bool hand=r.kind==weapon,open=!trading() && r.kind==container;
        bool compare=trading() && (hand || r.kind==armor) && !bag.tradeCard;
        bool pass=!trading() && hasDestination(r);
        bool sale=!trading() || bag.focus==0;
        int rows=4+(r.qty>1)+(open||hand)+sale+(sale && !r.protectedItem)+(compare||pass);
        int height=33+rows*30;
        int x=limit(bag.popupX,6,c.w-278),y=limit(bag.popupY,5,c.h-height-5),i=0;
        c.body({x,y,273,height});
        auto option=[&](Verb v,Str t,int icon,bool enabled=true,Str why="") {
            ui.action({x+20,y+17+(i++)*30,232,29},{v},t,icon,why,enabled);
        };
        option(Verb::Transfer,trading()?(bag.focus<2?tr("В предложение","Offer"):tr("Убрать","Remove")):(bag.focus?tr("Забрать","Take"):tr("Положить","Store")),265);
        if(r.qty>1)option(Verb::Quantity,tr("Количество","Quantity"),257,true,tr("Выбрать количество в стопке","Choose a quantity from the stack"));
        if(pass)option(Verb::PassTo,tr("Передать...","Give to..."),304,true,tr("Выбрать получателя в отряде","Choose a recipient in the party"));
        if(open)option(Verb::SubBag,tr("Открыть","Open"),257);
        if(compare)option(Verb::Compare,tr("Сравнить с экипировкой","Compare with equipment"),304);
        if(hand)option(Verb::Hand,bag.hand==1?tr("Сравнить с левой","Compare with left"):tr("Сравнить с правой","Compare with right"),261);
        option(Verb::Inspect,tr("Описание","Description"),259);
        option(Verb::Pin,r.fav?tr("Убрать из избранного","Remove from favorites"):tr("В избранное","Add to favorites"),83);
        if(sale)option(Verb::Mark,r.junk?tr("Снять отметку","Unmark"):tr("Отметить на продажу","Mark for sale"),84,!r.protectedItem,
            r.protectedItem?tr("Эту вещь нельзя добавить в массовую продажу","Cannot add this item to Sell Junk"):tr("Одна стопка","One stack"));
        if(sale && !r.protectedItem)option(Verb::MarkType,pref('J',r.pid)?tr("Снять со всего типа","Unmark this type"):tr("Отметить весь тип","Mark this type"),261,true,tr("Для всех вещей этого типа","All items of this type"));
        option(Verb::Cancel,tr("Назад","Back"),253);
        return;
    }
    if (offer.capacity) {destinationPanel();return;}
    c.body({350,167,416,198});
    c.glass({366,181,384,86});
    if(offer.warning) {
        c.text({385,197,346,20},tr("Потеря при обмене   $","Trade loss   $")+num(offer.delta()),amber,1);
        c.text({385,218,346,17},tr("Предложение дороже встречного.","Your offer is worth more."),soft,1);
        c.text({385,235,346,17},tr("Завершить сделку с потерей?","Trade at a loss?"),soft,1);
        ui.push({370,289,178,30},{Verb::AcceptLoss},tr("Обменять","Trade"));
        ui.push({556,289,185,30},{Verb::Cancel},tr("Вернуться","Go back"));
    } else {
        auto max=offer.maxPayment(offer.amountSide);
        c.text({383,197,350,20},offer.amountSide?tr("Получить от торговца","Get from merchant"):tr("Отдать от отряда","Pay from party"),soft,1);
        c.text({383,220,350,21},"$"+num(offer.digits)+tr("_    Доступно: $","_    Available $")+num(max),green,1);
        ui.keycap({371,268,82,28},{Verb::Minimum},tr("Ноль","Zero"));
        ui.keycap({456,268,82,28},{Verb::Minus},"-");
        ui.keycap({541,268,82,28},{Verb::Plus},"+");
        ui.keycap({626,268,114,28},{Verb::Maximum},tr("Все","All"));
        ui.push({370,310,178,30},{Verb::Confirm},tr("Принять","Set amount"));
        ui.push({556,310,185,30},{Verb::Cancel},tr("Отмена","Cancel"));
    }
}
void drawExchange() {
    exchangeLists();
    auto& c=canvas();
    for (int pane=0;pane<2;++pane) {
        int x=stockX[pane]+9;
        auto& list=bag.list[pane];
        if (!list.path.empty()) {
            auto* folder=list.resolve(pane?contact():bag.who());
            ui.keycap({x,25,334,26},{Verb::Back,0,pane},"<  "+nameOf(folder),tr("Выйти из контейнера","Leave container"));
        } else if (!pane && !multipleOwners()) {
            ui.header({x,25,334,26},nameOf(bag.who()));
        } else if (!pane) {
            selector({x,25,trading()?245:334,26},bag.owner,Verb::Source,bag.group?tr("Отряд","Party"):nameOf(bag.who()));
            if (trading()) ui.keycap({x+247,25,87,26},{Verb::Group},tr("Все","All"),tr("Вещи отряда","Party items"),bag.group);
        } else {
            Str t=nameOf(contact());
            ui.header({x,25,334,26},t.empty()?tr("Добыча","Loot"):t);
        }
        listControls({x,56,333,79},pane);
        listRowsView({stockX[pane]+7,139,336,317},pane,listRows,!pane && bag.group);
    }
    if (trading()) drawTerms(); else drawLootInfo();
    auto* p=bag.who();
    c.text({31,474,324,18},tr("Вес  ","Weight  ")+statsPair(burden(p),stat(p,12))+tr("     Свободно  ","     Free  ")+num(spare(p)),sand,1,true);
    if (!trading() && multipleOwners()) ui.add({31,474,324,36},{Verb::Owner},tr("Выбрать получателя по свободному месту","Choose a recipient by free capacity"));
    gauge({31,494,325,15},burden(p),stat(p,12),spare(p)<0?red:green);
    c.slit({385,478,548,30});
    Str info=trading()?tr("Отряд  $","Party  $")+num(funds())+tr("     Торговец  $","     Merchant  $")+num(spendable(contact())):
        transferSummary(false);
    c.text({395,478,527,30},ui.status.empty()?info:ui.status,green,1);
    ui.push({942,478,143,30},{Verb::Close},ui.kind==Screen::Trade?tr("К диалогу","Talk"):tr("Готово","Done"));
    drawExchangeModal();
}

void dismissExchangeModal() {
    offer.capacity=offer.amount=offer.warning=offer.typing=offer.giving=false;
    offer.allWeight=-1;
    bag.resetModal();
}
bool exchangeModal() {return offer.capacity || offer.amount || offer.warning || bag.modal();}
void setBagOwner(int idx) {
    if (unsigned(idx)>=party().size() || person(idx)==contact()) return;
    bag.owner=idx;bag.group=false;
    bag.list[0].reset();bag.list[0].path.clear();bag.fresh();
}
void postTransfer(int amount) {
    Row row=bag.selected();
    if (!row.valid() || amount<1 || amount>row.qty || !exchangeAllowed(ui.kind)) return;
    if(!trading() && bag.pending.v==Verb::TransferTo){
        sendSelection(row,amount);
    }else if (trading()) {
        if (bag.focus<2) offer.deposit(bag.focus,row,amount);
        else offer.withdraw(bag.focus-2,bag.list[bag.focus].cursor,amount);
    } else {
        Obj* dest=transferTarget();
        if (bag.focus && isMember(dest) && amount*int64_t(row.weight)>spare(dest)) {
            offer.capacity=true;return;
        }
        if (moveRow(row,dest,amount) && diagnostics) trace("loot moved="+num(amount)+" side="+num(bag.focus));
    }
    bag.fresh();ui.lastHover=nowMs();ui.lastClick=0;
}
void chooseQuantity(Event e,bool manual=false) {
    Row row=bag.selected();
    if (!row.it) return;
    if ((manual || e.ctrl) && row.qty>1) {
        bag.pending={Verb::Transfer};bag.quantity=e.shift?row.qty:1;bag.numberInput=false;return;
    }
    postTransfer(e.shift?row.qty:1);
}
void exchangeClick(Act a,Event e,bool twice) {
    auto dir=e.code==1?-1:1;
    bag.popup=false;
    if (a.v!=Verb::Find && a.v!=Verb::Language) bag.edit=-1;
    switch (a.v) {
    case Verb::Compact:bag.drawer=!bag.drawer;return;
    case Verb::Hand:
        if(bag.selected().kind==weapon){
            bag.hand=3-bag.hand;
            if(bag.compact())bag.drawer=true;
            if(trading())bag.tradeCard=true;
        }
        return;
    case Verb::Compare:
        if(trading()) {
            bag.tradeCard=!bag.tradeCard;
            if(bag.compact())bag.drawer=true;
        }
        return;
    case Verb::Cancel: dismissExchangeModal();return;
    case Verb::Deal:completeDeal(false);return;
    case Verb::AcceptLoss:if (offer.warning) completeDeal(true);return;
    case Verb::SellAll:addJunk();return;
    case Verb::TakeAll:collectAll();return;
    case Verb::EmptyTray:offer.clear();bag.focus=0;return;
    case Verb::Payment:
        offer.amount=true;offer.amountSide=a.n;offer.typing=false;
        offer.digits=std::max(0,offer.cash*(a.n?-1:1));return;
    case Verb::CashAuto:offer.automatic=!offer.automatic;offer.refresh();return;
    case Verb::PassTo:
        if (!trading() && hasDestination(bag.selected()))offer.capacity=offer.giving=true;
        return;
    case Verb::TransferTo:chooseDestination(a.n,e);return;
    case Verb::Recipient:case Verb::Owner:
        offer.capacity=true;return;
    case Verb::Source: {
        auto team=party();
        int m=int(team.size());
        if(!multipleOwners())return;
        int i=bag.owner;
        do {i=(i+m+dir*a.n)%m;} while(team[i]==contact() && i!=bag.owner);
        setBagOwner(i);return;
    }
    case Verb::Select: {
        auto& list=bag.list[a.pane];
        if (unsigned(a.n)>=list.rows.size()) return;
        bag.focus=a.pane;bag.fresh();list.select(a.n,spaceFor(a.pane));
        if(e.code==1 && a.pane<2) {bag.popup=true;bag.popupX=e.x;bag.popupY=e.y;}
        else if(twice || e.ctrl || e.shift || e.code==1) chooseQuantity(e);
        return;
    }
    case Verb::SubBag: {
        Row row=bag.selected();auto& list=bag.list[bag.focus];
        if (trading() || row.kind!=container || !row.valid() || list.path.size()>=9) return;
        list.path.emplace_back(row.id,row.pid);list.clearFilters();return;
    }
    case Verb::Transfer:chooseQuantity(e);return;
    case Verb::Quantity:chooseQuantity(e,true);return;
    case Verb::Confirm:
        if (offer.amount) {
            offer.cash=offer.digits*(offer.amountSide?-1:1);offer.automatic=false;offer.refresh();
            offer.amount=false;
        } else if(bag.quantity) {postTransfer(bag.quantity);bag.resetModal();}
        return;
    case Verb::Minimum:case Verb::Maximum:case Verb::Minus:case Verb::Plus:
        if (offer.amount) {
            int max=offer.maxPayment(offer.amountSide);
            int step=e.shift?100:e.ctrl?10:1;
            offer.digits=limit(a.v==Verb::Minimum?0:a.v==Verb::Maximum?max:offer.digits+(a.v==Verb::Plus?step:-step),0,max);
            return;
        } break;
    default:break;
    }
    itemClick(a,e,twice);
}
void exchangeKey(Event e) {
    int k=e.code;
    ui.dirty=true;
    if (k==DIK_ESCAPE) {
        if (exchangeModal()) dismissExchangeModal();
        else if (bag.edit<0 && bag.tradeCard) bag.tradeCard=false;
        else if (bag.edit<0 && bag.drawer) bag.drawer=false;
        else if (bag.edit>=0) bag.edit=-1;
        else if (!bag.list[bag.focus].path.empty()) itemClick({Verb::Back,0,bag.focus},e,false);
        else closeScreen();
        return;
    }
    if (bag.details) {itemKey(e);return;}
    if (offer.capacity || offer.warning || bag.popup) return;
    if (offer.amount || bag.quantity) {
        if (k==DIK_RETURN) {exchangeClick({Verb::Confirm},e,false);return;}
        int& v=offer.amount?offer.digits:bag.quantity;
        bool& seen=offer.amount?offer.typing:bag.numberInput;
        int hi=offer.amount?offer.maxPayment(offer.amountSide):bag.selected().qty;
        if (k==DIK_BACK) v/=10;
        if (k>=2 && k<=11) {
            v=(int)std::min<int64_t>((seen?int64_t(v)*10:0)+(k-1)%10,hi);seen=true;
        }
        if (k==DIK_UP || k==DIK_ADD) v+=e.shift?10:1;
        if (k==DIK_DOWN || k==DIK_SUBTRACT) v-=e.shift?10:1;
        v=limit(v,offer.amount?0:1,hi);
        return;
    }
    if (bag.edit>=0) {itemKey(e);return;}
    int pane=bag.focus%2;
    if (bag.compact() && bag.drawer) pane=1;
    else if (ui.mx>=(bag.compact()?402:stockX[1])) pane=1;
    else if (ui.mx>=0 && ui.mx<stockX[0]+350) pane=0;
    if ((k==DIK_F && e.ctrl) || (k>=DIK_1 && k<=DIK_7)) {
        bag.focus=pane;itemKey(e);return;
    }
    if (bag.compact() && k==DIK_SPACE) {bag.drawer=!bag.drawer;return;}
    if (k==DIK_TAB || k==DIK_LEFT || k==DIK_RIGHT) {
        bag.focus=k==DIK_TAB?(bag.focus+1)%(trading()?4:2):k==DIK_LEFT?0:1;
        bag.fresh();return;
    }
    if (k==DIK_RETURN) {chooseQuantity(e);return;}
    if(k==DIK_HOME || k==DIK_END){
        auto& list=bag.list[bag.focus];
        list.select(k==DIK_HOME?0:int(list.rows.size())-1,spaceFor(bag.focus));bag.fresh();return;
    }
    if (k==DIK_T && ui.kind==Screen::Trade) {closeScreen();return;}
    if (k==DIK_M && trading()) {completeDeal(false);return;}
    if (k==DIK_A && !trading()) {collectAll();return;}
    if (k==DIK_UP || k==DIK_DOWN || k==DIK_PRIOR || k==DIK_NEXT) {
        auto& list=bag.list[bag.focus];
        int count=spaceFor(bag.focus);
        list.select(list.cursor+(k==DIK_UP || k==DIK_PRIOR?-1:1)*(k==DIK_PRIOR || k==DIK_NEXT?count:1),count);
        bag.fresh();
    }
}
void exchangeDrag(Act from,Act to,Event e) {
    if (exchangeModal() || from.v!=Verb::Select) return;
    if (to.v!=Verb::Select && to.v!=Verb::Scroll && to.v!=Verb::Transfer && to.v!=Verb::Inspect) return;
    if (to.v==Verb::Scroll || to.v==Verb::Select) {
        if (trading()?to.pane!=((from.pane+2)%4):to.pane==from.pane) return;
    }
    auto& list=bag.list[from.pane];
    if (unsigned(from.n)>=list.rows.size()) return;
    bag.focus=from.pane;list.select(from.n,spaceFor(from.pane));chooseQuantity(e);
}
void exchangeScroll(Act a,int amount) {
    if (offer.amount) {offer.digits=limit(offer.digits-amount,0,offer.maxPayment(offer.amountSide));return;}
    if (offer.warning || offer.capacity || bag.popup) return;
    if ((a.v==Verb::Select || a.v==Verb::Scroll || a.v==Verb::ScrollTrack) && a.pane>=2) {
        auto& l=bag.list[a.pane];
        l.start=limit(l.start+amount,0,int(l.rows.size())-offerRows);
        l.select(limit(l.cursor+amount,l.start,l.start+offerRows-1),offerRows);
        bag.focus=a.pane;return;
    }
    itemScroll(a,amount);
}
} // namespace refit
