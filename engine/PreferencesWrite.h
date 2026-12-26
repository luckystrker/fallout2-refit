// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace refit {
struct IniEdit {
    Str path,section,key,data,before;
};
bool persist(std::vector<IniEdit>& entries){
    int done=0;
    for(auto& change:entries){
        change.before=readIni(change.path,change.section.c_str(),change.key,"\x1b");
        if(!writeIni(change.path,change.section.c_str(),change.key,change.data) ||
           readIni(change.path,change.section.c_str(),change.key)!=change.data){
            for(int n=done;n>=0;--n){
                auto& e=entries[n];
                WritePrivateProfileStringA(e.section.c_str(),e.key.c_str(),
                    e.before=="\x1b"?nullptr:e.before.c_str(),e.path.c_str());
            }
            return false;
        }
        ++done;
    }
    return true;
}
bool Preferences::write(const Preferences& old)const{
    std::vector<IniEdit> work;
    auto put=[&](const Str& path,const char* section,const char* k,int v){
        work.push_back({path,section,k,num(v),{}});
    };
    // Pass one records changes only. Preferences the player didn't touch
    // retain their exact precision, even if the label rounds them for display.
    for(int i=0;i<OptionCount;++i)if(old[i]!=value[i]){
        auto& d=optionDefs[i];int n=value[i];
        switch(d.store){
            case RefitSetting:put(prefsPath,"Options",d.key,n);break;
            case SfallInitial:put(enginePath,"Speed",d.key,n);break;
            case HrpFile:
                if(i==Resolution){
                    put(hrpPath,"MAIN","SCR_WIDTH",n?resolutions[n][0]:initialW);
                    put(hrpPath,"MAIN","SCR_HEIGHT",n?resolutions[n][1]:initialH);
                    put(hrpPath,"MAIN","WIN_DATA",0);
                }else put(hrpPath,"MAIN",d.key,n);
                break;
            case KeyboardScheme:put(prefsPath,"Controls","Profile",bindings.profile);break;
            case SfallParty:put(partyPath,"CombatControl","Mode",n==1?3:n);break;
        }
    }
    if(bindings.profile==2)for(int i=1;i<CommandCount;++i)
        if(old.bindings.profile!=2 || old.bindings.get(i)!=bindings.get(i))
            put(prefsPath,"Keys",commands[i].ini,bindings.get(i));
    if(!persist(work))return false;
    bool changed=false;
    for(int i=0;i<OptionCount;++i)if(old[i]!=value[i]){
        auto& d=optionDefs[i];int n=value[i];
        switch(d.store){
            case EngineInt:world::setInt(d.address)=n;changed=true;break;
            case EngineVolume:world::setInt(d.address)=int(std::lround(n*32767./100));changed=true;break;
            case EngineReal:writeReal(d.address,n/100.0);changed=true;break;
            case SfallInitial:sfall::RefitSpeed(n);break;
        }
    }
    if(changed)world::setInt(FO_VAR_changed)=1;
    return true;
}
} // namespace refit
