// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace preview {
int page=0,quickPage=0,quickIndex=0,engineWrites=0,engineLoads=0,saveResult=1;
bool movingHero=false;
Str saveSandbox;
std::function<long(long)> titlePreferences;
namespace func {
long do_prefscreen(long mode){return titlePreferences?titlePreferences(mode):-1;}
const char* skill_name(long index){return messages[{20,100+index}].c_str();}
const char* skill_description(long index){return messages[{20,200+index}].c_str();}
long skill_level(Obj*,long n){return skillValue[n]?skillValue[n]:n*7+10;}
long game_ui_is_disabled(){return 0;}
long anim_busy(Obj*){return movingHero?-1:0;}
long map_bk_processes_are_disabled(){return 0;}
long map_disable_bk_processes(){return 1;}
void map_enable_bk_processes(){}
long stat_pc_get(long index){return var::curr_pc_stat[index];}
long LSGameStart(long){return -1;}
long LSGameEnd(long){return 0;}
long get_input(){return 27;}
long SaveGame(long mode){
    if(saveSandbox.empty())throw std::runtime_error("Save outside private fixture");
    check(mode==2 && var::quick_done==1 && page==quickPage && quickIndex==var::slot_cursor,"Engine save selection");
    ++engineWrites;return saveResult;
}
long LoadGame(long mode){
    if(saveSandbox.empty())throw std::runtime_error("Load outside private fixture");
    check(mode==2 && var::quick_done==1,"Engine load selection");
    int n=page+var::slot_cursor+1;
    std::ifstream f(saveSandbox+"\\SLOT"+(n<10?"0":"")+std::to_string(n)+"\\sfallgv.sav",std::ios::binary);
    unsigned count=0;
    check(bool(f.read(reinterpret_cast<char*>(&count),4)) && count<=32,"Open fixture globals");
    prefs.clear();
    for(unsigned i=0;i<count;++i){
        char key[8]{};
        int value=0,pad=0;
        check(bool(f.read(key,8).read(reinterpret_cast<char*>(&value),4).read(reinterpret_cast<char*>(&pad),4)),
            "Load fixture record");
        prefs[Str(key,8)]=value;
    }
    ++engineLoads;return 1;
}
}
}
namespace sfall {
long ExtraSaveSlots::GetQuickSavePage(){return preview::quickPage;}
long ExtraSaveSlots::GetSaveSlot(){return preview::page+preview::var::slot_cursor;}
void ExtraSaveSlots::SetSaveSlot(long p,long slot){preview::page=p;preview::var::slot_cursor=slot;}
void ExtraSaveSlots::SetQuickSaveSlot(long p,long slot,long){preview::quickPage=p;preview::quickIndex=slot;}
int speedTest=0;
void RefitSpeed(int p){speedTest=p;}
long RefitSaveNow(){return refit::vaultSave(2);}
}
