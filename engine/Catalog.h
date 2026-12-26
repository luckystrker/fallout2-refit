// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace refit {
// Zero-based slots are used only at the sfall boundary. All catalogue numbers
// refer to the visible SLOT01 ... SLOT1000 directories.
enum SaveKind { AllKinds, Manual, Quick, Automatic, Legacy };
constexpr Captions<5> saveKinds={{Phrase{"Все","All"},Phrase{"Ручные","Manual"},Phrase{"Быстрые","Quick"},Phrase{"Авто","Auto"},Phrase{"Старые сохранения","Old saves"}}};
using Stamp=unsigned long long;
Str readIni(const Str& path,const char* group,const Str& key,const Str& fallback=""){
    char data[1024]={};
    GetPrivateProfileStringA(group,key.c_str(),fallback.c_str(),data,sizeof data,path.c_str());
    return data;
}
bool writeIni(const Str& path,const char* group,const Str& key,const Str& value){
    return WritePrivateProfileStringA(group,key.c_str(),value.c_str(),path.c_str())!=0;
}
Stamp stampOf(FILETIME ft){return (Stamp(ft.dwHighDateTime)<<32)|ft.dwLowDateTime;}
Str savedAt(Stamp stamp){
    FILETIME utc{DWORD(stamp),DWORD(stamp>>32)},local{};
    SYSTEMTIME t{};
    if(!FileTimeToLocalFileTime(&utc,&local) || !FileTimeToSystemTime(&local,&t))return "";
    return formatDate(t.wDay,t.wMonth,t.wYear)+"   "+digits(t.wHour)+":"+digits(t.wMinute);
}
Str playTime(int seconds){
    return num(seconds/3600)+tr(" ч. "," h ")+digits(seconds/60%60)+tr(" мин."," min");
}
struct SaveInfo {
    int number=0,run=0,kind=Legacy,level=0,seconds=-1,map=-1,nonce=0;
    Stamp stamp=0;
    Str name,comment,filename,location;
    Clock clock;
    Frame thumb;
    bool managed=false;
    bool header(const Byte* buf,size_t length) {
        if(length<29923 || std::memcmp(buf,"FALLOUT SAVE FILE\0",18)!=0)return false;
        auto read16=[&](int p){return (int(buf[p])<<8)+int(buf[p+1]);};
        auto text=[&](int pos,int count){
            Str result;
            for(int i=0;i<count && buf[pos+i];++i)if(buf[pos+i]>=32)result+=char(buf[pos+i]);
            return result;
        };
        name=text(29,32);comment=text(61,30);filename=text(115,16);
        clock.month=read16(101);clock.day=read16(103);clock.year=read16(105);
        clock.minutes=((unsigned(read16(107))*65536u+unsigned(read16(109)))/600u)%1440;
        map=read16(113);
        if(clock.month<1 || clock.month>12 || clock.day<1 || clock.day>31)return false;
        thumb.width=224;thumb.height=133;thumb.data.assign(buf+131,buf+29923);
        return true;
    }
    Str title()const{
        if(kind==Quick)return tr("Быстрое сохранение","Quicksave");
        if(kind==Automatic)return tr("Автосохранение","Autosave");
        return comment.empty()?(tr("Ячейка ","Slot ")+num(number)):comment;
    }
    bool canReplace(int thisRun,int type)const{
        if(!managed || run<=0 || run!=thisRun || kind!=type || nonce<=0)return false;
        return type==Manual?(number>=1 && number<=500) || (number>990 && number<=1000):
            (type==Quick || type==Automatic) && number>=501 && number<=990;
    }
};
bool plainFile(const Str& path,bool directory=false) {
    auto flags=GetFileAttributesA(path.c_str());
    return flags!=INVALID_FILE_ATTRIBUTES && !(flags&FILE_ATTRIBUTE_REPARSE_POINT) &&
           bool(flags&FILE_ATTRIBUTE_DIRECTORY)==directory;
}
Stamp fileStamp(const Str& path) {
    WIN32_FILE_ATTRIBUTE_DATA data{};
    if(!GetFileAttributesExA(path.c_str(),GetFileExInfoStandard,&data) ||
        data.dwFileAttributes&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT))return 0;
    return stampOf(data.ftLastWriteTime);
}
Str fileReceipt(const Str& path){
    // Compare contents as well as the modification time before recycling.
    // Cache no slot contents or private data in the source tree.
    Stamp stamp=fileStamp(path);
    if(!stamp)return {};
    std::ifstream input(path,std::ios::binary);
    if(!input)return {};
    unsigned value=2166136261u;
    char buf[16384];
    while(input) {
        input.read(buf,sizeof buf);
        for(int i=0;i<int(input.gcount());++i)value=(value^Byte(buf[i]))*16777619u;
    }
    if(!input.eof())return {};
    return std::to_string(stamp)+"-"+std::to_string(value);
}
// Fallout may store maps, companions and custom script data in the same
// slot tree. Check all of it before the engine recycles an owned directory.
// A failed or partial walk denies replacement, it never authorizes a write.
struct SlotManifest {
    struct Entry {bool directory;Stamp size,time;};
    std::map<Str,Entry> entries;
    Str base;
    bool scan(const Str& path,int depth=0){
        if(path.size()+3>=MAX_PATH || !plainFile(path,true))return false;
        WIN32_FIND_DATAA entry{};
        auto h=FindFirstFileA((path+"\\*").c_str(),&entry);
        if(h==INVALID_HANDLE_VALUE)return false;
        bool ok=true;
        do{
            Str name=entry.cFileName;
            if(name=="." || name=="..")continue;
            auto file=path+"\\"+name;
            if((entry.dwFileAttributes&FILE_ATTRIBUTE_REPARSE_POINT) || file.size()>=MAX_PATH){ok=false;break;}
            Str relative=file.substr(base.size()+1);
            bool dir=bool(entry.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY);
            auto size=(Stamp(entry.nFileSizeHigh)<<32)|entry.nFileSizeLow;
            entries.emplace(relative,Entry{dir,dir?0:size,dir?0:stampOf(entry.ftLastWriteTime)});
            if(dir && (depth>=4 || !scan(file,depth+1))){ok=false;break;}
        }while(FindNextFileA(h,&entry));
        ok=ok && GetLastError()==ERROR_NO_MORE_FILES;
        FindClose(h);
        return ok;
    }
    // This is a change detector for local files, never a signature of origin.
    // A fresh byte-for-byte pass is mandatory on the slot selected for reuse.
    static void mix(Stamp& value,const Str& text){
        for(Byte b:text)value=(value^b)*1099511628211ull;
        value=(value^255)*1099511628211ull;
    }
    bool ordinary(const Str& file)const{
        auto h=CreateFileA(file.c_str(),FILE_READ_ATTRIBUTES,
             FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,nullptr,OPEN_EXISTING,FILE_FLAG_OPEN_REPARSE_POINT,nullptr);
        if(h==INVALID_HANDLE_VALUE)return false;
        BY_HANDLE_FILE_INFORMATION attr{};
        bool ok=GetFileInformationByHandle(h,&attr) && attr.nNumberOfLinks==1 &&
            !(attr.dwFileAttributes&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_READONLY));
        CloseHandle(h);
        return ok;
    }
    Str verify(const Str& folder,bool exact){
        base=folder;
        if(!scan(base))return {};
        Stamp meta=14695981039346656037ull;
        for(auto& record:entries){
            auto& e=record.second;
            mix(meta,record.first);mix(meta,e.directory?"d":"f");
            mix(meta,std::to_string(e.time));mix(meta,std::to_string(e.size));
        }
        static std::map<Str,std::pair<Stamp,Str>> cache;
        auto& prior=cache[base];
        if(!exact && prior.first==meta && !prior.second.empty())return prior.second;
        prior={};
        Stamp contents=meta;
        for(auto& record:entries){
            if(record.second.directory)continue;
            Str path=base+"\\"+record.first;
            if(!ordinary(path))return {};
            Str receipt=fileReceipt(path);
            if(receipt.empty())return {};
            mix(contents,receipt);
        }
        prior={meta,std::to_string(meta)+"-"+std::to_string(contents)};
        return prior.second;
    }
};
struct ArchiveIndex {
    Str root,records;
    std::vector<SaveInfo> slots;
    std::array<bool,1001> occupied{};
    int activeRun=0,activeLegacy=0;
    static bool earlier(const SaveInfo& a,const SaveInfo& b){
        return a.stamp==b.stamp?a.number<b.number:a.stamp>b.stamp;
    }
    static bool allowed(int number){return number>0 && number<=1000;}
    Str folder(int n)const{return root+"\\SLOT"+digits(n);}
    Str saveFile(int n)const{return folder(n)+"\\SAVE.DAT";}
    Str globals(int n)const{return folder(n)+"\\sfallgv.sav";}
    void setPath(){
#ifdef REFIT_PREVIEW
        root=preview::path+"\\data\\savegame";
        records=".\\RenderCatalogue.ini";
        if(!preview::saveSandbox.empty()){
            root=preview::saveSandbox;
            records=root+"\\receipt.ini";
        }
#else
        const char* data=world::patches;
        root=(data && *data?Str(data):readIni(".\\fallout2.cfg","system","master_patches","data"))+"\\savegame";
        records=".\\RefitRecords.ini";
#endif
    }
    const SaveInfo* get(int n)const{for(auto& s:slots)if(s.number==n)return &s;return nullptr;}
    const SaveInfo* latest(int run,int kind=AllKinds)const{
        if(run<=0)return nullptr;
        for(auto& s:slots)if(s.run==run && (kind==AllKinds || s.kind==kind))return &s;
        return nullptr;
    }
    const SaveInfo* resume()const{
        if(auto* s=latest(activeRun))return s;
        if(auto* s=get(activeLegacy))if(s->kind==Legacy)return s;
        return slots.empty()?nullptr:&slots.front();
    }
    Str receipt(const SaveInfo& s,bool exact=true)const{
        Str state=SlotManifest{}.verify(folder(s.number),exact);
        if(state.empty())return {};
        return "2/"+num(s.run)+"/"+num(s.kind)+"/"+num(s.nonce)+"/"+state;
    }
    bool readMeta(SaveInfo& s)const{
        auto filename=globals(s.number);
        if(!plainFile(filename))return false;
        std::ifstream input(filename,std::ios::binary);
        unsigned count=0;
        if(!input.read(reinterpret_cast<char*>(&count),4) || count>262144)return false;
        int run=0,type=0,slot=0,nonce=0;
        for(unsigned i=0;i<count;++i){
            char buf[16];
            if (!input.read(buf,sizeof buf))return false;
            if(buf[0]!='R' || buf[1]!='f')continue;
            int v=0;std::memcpy(&v,buf+8,4);
            Str key(buf,8);
            if(key=="RftRun03")run=v;
            if(key=="RftLvl02" && v>0 && v<=99)s.level=v;
            if(key=="RftPlay3" && v>=0)s.seconds=v;
            if(key=="RftKind3")type=v;
            if(key=="RftSlot3")slot=v;
            if(key=="RftMark3")nonce=v;
        }
        if(slot!=s.number || run<=0 || nonce<=0 || type<Manual || type>Automatic)return false;
        s.run=run;s.kind=type;s.nonce=nonce;
        return true;
    }
    bool inspect(int number,SaveInfo& s,bool verify=true,bool exact=true)const{
        if(!allowed(number) || !plainFile(folder(number),true))return false;
        s=SaveInfo{};s.number=number;
        auto path=saveFile(number);
        s.stamp=fileStamp(path);
        if(!s.stamp)return false;
        std::ifstream input(path,std::ios::binary);
        Byte data[29923];
        if(!input.read(reinterpret_cast<char*>(data),sizeof data) || !s.header(data,sizeof data))return false;
        if(readMeta(s) && verify){
            auto token=readIni(records,"Completed",num(number));
            s.managed=!token.empty() && token==receipt(s,exact);
            if(!s.managed){s.run=0;s.kind=Legacy;}
        }
        if(s.map>=0 && s.map<world::getInt(FO_VAR_wmMaxMapNum)) {
            long town=-1;
            game::wmMatchAreaFromMap(s.map,&town);
            if(town>=0)s.location=msg(8,1500+town);
            if(s.location.empty())s.location=label(game::map_get_short_name(s.map));
        }
        if(s.location.empty())s.location=s.filename.substr(0,s.filename.find('.'));
        return true;
    }
    void read(){
        setPath();slots.clear();occupied.fill(false);
        activeRun=GetPrivateProfileIntA("Current","Run",0,records.c_str());
        activeLegacy=GetPrivateProfileIntA("Current","Legacy",0,records.c_str());
        if(!plainFile(root,true))return;
        WIN32_FIND_DATAA data{};
        auto handle=FindFirstFileA((root+"\\SLOT*").c_str(),&data);
        if(handle==INVALID_HANDLE_VALUE)return;
        do{
            int n=std::atoi(data.cFileName+4);
            if(!allowed(n) || _stricmp(data.cFileName,("SLOT"+digits(n)).c_str()))continue;
            occupied[n]=true;
            SaveInfo info;
            if(inspect(n,info,true,false))slots.push_back(std::move(info));
        }while(FindNextFileA(handle,&data));
        FindClose(handle);
        std::sort(slots.begin(),slots.end(),earlier);
    }
    int next(int run,int kind,int maximum=0)const{
        if(run<=0 || kind<Manual || kind>Automatic)return 0;
        if(kind!=Manual){
            int n=0,last=0;
            for(auto& s:slots)if(s.canReplace(run,kind)){++n;last=s.number;}
            if(n>=std::max(1,maximum))return last;
        }
        for(int i=1;i<=1000;++i)if(!occupied[i] && ((i>=501 && i<=990)==(kind!=Manual)))return i;
        return 0;
    }
    bool safe(int n,int run,int kind,bool confirmed)const{
        if(!allowed(n) || !plainFile(root,true) || run<=0 || kind<Manual || kind>Automatic ||
           (kind==Manual)==(n>=501 && n<=990))return false;
        if(!occupied[n]){
            if(GetFileAttributesA(folder(n).c_str())!=INVALID_FILE_ATTRIBUTES)return false;
            return GetLastError()==ERROR_FILE_NOT_FOUND;
        }
        auto* before=get(n);
        if(!before || (kind==Manual && !confirmed) || !before->canReplace(run,kind))return false;
        SaveInfo live;
        if(!inspect(n,live) || !live.canReplace(run,kind) || before->stamp!=live.stamp || before->nonce!=live.nonce)return false;
        return true;
    }
    bool completed(int n,int run,int kind,int token){
        SaveInfo actual;
        if(!inspect(n,actual,false) || run!=actual.run || kind!=actual.kind || token!=actual.nonce ||
           !plainFile(folder(n)+"\\sfalldb.sav"))return false;
        std::ifstream db(folder(n)+"\\sfalldb.sav",std::ios::binary);
        if(!db || !db.seekg(-4,std::ios::end) || db.get()!=0xCC)return false;
        auto stamp=receipt(actual);
        return !stamp.empty() && writeIni(records,"Completed",num(n),stamp);
    }
    void remember(int run,int legacy=0){
        activeRun=run;activeLegacy=legacy;
        writeIni(records,"Current","Run",num(run));
        writeIni(records,"Current","Legacy",num(legacy));
    }
};
ArchiveIndex catalogue;
} // namespace refit
