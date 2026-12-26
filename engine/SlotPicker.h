// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace refit {
// Use the owner's actual quick slots, even from the combined party list.
// Drawing the tray during a drag never changes the selection or assignment.
struct SlotPicker {
    static constexpr int pitch=69,boxW=734;
    int x=(canvas().w-boxW)/2;
    Rect tray(bool drag)const{return {x,drag?3:canvas().h/2-103,boxW,drag?108:206};}
    Rect cell(int index,bool drag)const{
        return {x+22+index*pitch,tray(drag).y+(drag?36:72),pitch-1,58};
    }
    int at(int mx,int my,bool drag)const{
        for(int i=0;i<10;++i)if(cell(i,drag).inside(mx,my))return i;
        return -1;
    }
    void draw(Row source,bool drag)const{
        if(!source.it || !isMember(source.bag))return;
        auto& c=canvas();
        auto r=tray(drag);
        if(drag){c.metal(r);ui.add(r,{});}
        else c.body(r);
        int y=r.y+(drag?9:17);
        int hovered=at(ui.mx,ui.my,drag);
        c.plate({x+21,y,235,25});
        c.text({x+26,y,225,25},upper(nameOf(source.bag)),brass,1,true);
        c.slit({x+260,y,450,25});
        Str status=tr("Выберите быстрый слот","Choose a quick slot");
        if(hovered>=0){
            auto item=shortcut(source.bag,hovered);
            status=(item.title.empty()?tr("Свободно","Free"):item.title)+keys.hint(Slot1+hovered);
        }
        c.text({x+266,y,437,25},status,hovered==-1?soft:green,1);
        if(!drag)c.text({x+28,y+25,boxW-56,30},source.title,cream,1,true);
        for(int i=0;i<10;++i){
            Rect b=cell(i,drag);Act a{Verb::Shortcut,i+1};
            auto item=shortcut(source.bag,i);
            drawSlot(c,b,item,i,hovered==i,ui.pressed==a || item.pid==source.pid);
            ui.add(b,a,(item.title.empty()?tr("Свободно","Free"):item.title)+keys.hint(Slot1+i));
        }
        if(!drag){
            c.slit({x+22,r.y+141,505,40});
            c.text({x+31,r.y+142,486,37},tr("ЛКМ назначить    /    ПКМ освободить","Click to assign    /    Right-click to clear"),soft,1);
            ui.push({x+537,r.y+144,173,34},{Verb::Cancel},tr("Назад","Back"),tr("Выйти   [Esc]","Exit   [Esc]"));
        }
    }
};
void bindSlot(int slot,bool clear=false) {
    auto row=bag.selected();
    if (slot<0 || slot>9 || !row.it || !isMember(row.bag)) {bag.resetModal();return;}
    if(!row.valid() && (bag.equip<0 || gear(row.bag,bag.equip)!=row.it)){bag.resetModal();return;}
    assign(row.bag,slot,clear?0:row.pid);
    ui.message((clear?tr("Слот освобождён","Slot cleared"):row.title)+keys.hint(Slot1+slot));
    if(!clear)bag.resetModal();
}
} // namespace refit
