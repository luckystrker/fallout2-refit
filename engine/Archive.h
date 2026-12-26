// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace refit {
struct Record {
    Str title;
    int start=0,movie=-1;
};
struct Archives {
    std::vector<Record> records;
    Str document;
    int selected=-1,start=0,offset=0,visible=1;
    void select(int n) {
        if(unsigned(n)>=records.size())return;
        selected=n;offset=0;
        start=limit(start,n-visible+1,n);
        document.clear();
        if(records[n].movie>=0)return;
        for(int i=0;i<500;i++) {
            Str s=msg(11,records[n].start+i);
            if(s.empty() || s=="**END-DISK**")break;
            if(s=="**END-PAR**")document+="\n\n";
            else {if (!document.empty() && document.back()!='\n')document+=" ";document+=s;}
        }
    }
    void init() {
        *this=Archives{};
        gameLines("data\\holodisk.txt",[&](const char* row){
            int gv=0,id=0,pos=0;
            if (sscanf_s(row," %d%*[, \t]%d%*[, \t]%d",&gv,&id,&pos)==3 && globalValue(gv)!=0) {
                auto title=msg(11,id);
                if(!title.empty())records.push_back({title,pos,-1});
            }
        });
        int ordinal=0;
        for (int i=2;i<=15;++i)if(game::gmovie_has_been_played(i))records.push_back({msg(11,500+i),0,++ordinal});
        if(!records.empty())select(0);
    }
    void watch() {
        if(unsigned(selected)>=records.size() || records[selected].movie<=0)return;
        int movie=records[selected].movie;
        ui.lock=true;ui.events.clear();
        if(ui.surface.ready())game::win_hide(ui.surface.id);
        game::PipArchives(1024);
        game::PipArchives(movie);
        if(ui.kind==Screen::Journal){ui.lock=false;ui.dirty=true;}
    }
    void draw(Rect r) {
        auto& c=canvas();
        int split=r.w*41/100;
        c.text({r.x,r.y,split-6,24},tr("АРХИВ   ","ARCHIVE   ")+num(int(records.size())),green);
        if(records.empty()) {
            c.text({r.x,r.y+82,r.w,26},tr("В архиве пока нет записей","No records in the archive yet"),olive,1);
            return;
        }
        int step=std::max(32,2*(fontHeight()+2)+1);
        visible=std::max(1,(r.h-80)/step);
        start=limit(start,0,int(records.size())-visible);
        ui.add({r.x,r.y+35,split,r.h-35},{Verb::Scroll});
        for(int j=0;j<visible && j+start<int(records.size());++j) {
            int i=j+start;
            Act a{Verb::Select,i};
            Rect row{r.x,r.y+33+j*step,split-13,step-2};
            auto& t=records[i];
            currentRow(row,i==selected,a==ui.over);
            c.text({row.x+4,row.y,26,row.h},t.movie>0?"[>]":"[#]",olive,1);
            c.paragraph({row.x+35,row.y+1,row.w-39,row.h-1},t.title,i==selected?green:soft,0,fontHeight()+1);
            ui.add(row,a,t.title);
        }
        rail({r.x+split-7,r.y+33,3,visible*step},start,visible,int(records.size()));
        pageDirections({r.x,r.bottom()-27,split-12,26},start,visible,int(records.size()));
        Rect box{r.x+split+9,r.y,r.w-split-9,r.h};
        auto& current=records[selected];
        c.text({box.x,box.y,box.w,24},upper(current.title),green);
        c.line(box.x,box.y+28,box.right()-2,box.y+28,88,true);
        if(current.movie>0) {
            c.fit(artBase+133,{box.x+10,box.y+52,box.w-20,box.h-143},110);
            tubeKey({box.x+12,box.bottom()-67,box.w-24,35},{Verb::Confirm},tr("Смотреть запись","View recording"),false,tr("Воспроизвести   [Enter]","Play   [Enter]"));
        } else {
            int h=fontHeight()+4, count=int(wrap(document,box.w-12).size()), lines=std::max(1,(box.h-80)/h);
            offset=limit(offset,0,count-lines);
            ui.add({box.x,box.y+37,box.w,lines*h},{Verb::Scroll,0,1},tr("Прокрутить запись","Scroll record"));
            c.paragraph({box.x,box.y+37,box.w-12,lines*h},document,soft,offset,h);
            rail({box.right()-5,box.y+37,3,lines*h},offset,lines,count,1);
            pageDirections({box.x,box.bottom()-27,box.w,26},offset,lines,count,1);
        }
    }
};
} // namespace refit
