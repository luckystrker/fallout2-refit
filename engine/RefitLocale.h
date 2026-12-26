// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace refit {
// The installed game can keep Russian text in text/english. Use the strings
// that actually reached the engine, independent of folder names and Windows.
// Keep the interface, the underlying content and the search keyboard separate.
bool gameEnglish=false,uiEnglish=false;
bool usesCyrillic(const Str& s){
    for(Byte c:s)if(c>=192 || c==168 || c==184)return true;
    return false;
}
bool detectEnglish(){
    int latin=0;
    for(int n:{0,6,7,9,12,15}){
        auto name=label(game::skill_name(n));
        if(usesCyrillic(name))return false;
        if(name.find_first_of("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz")!=Str::npos)++latin;
    }
    return latin>=2;
}
enum LocaleChoice { AutoLocale, Russian, English };
void setLocale(int choice){
    uiEnglish=choice==English || (choice==AutoLocale && gameEnglish);
}
const char* tr(const char* ru,const char* en){return uiEnglish?en:ru;}
// Tables resolve at the point of use. A hot language change must also reach
// option labels and command names initialized before Fallout loads its texts.
struct Phrase {
    const char *ru,*en;
    constexpr Phrase(const char* r="",const char* e=nullptr):ru(r),en(e?e:r){}
    const char* operator()()const{return tr(ru,en);}
};
template<size_t N> struct Captions {
    Phrase entries[N];
    const char* operator[](size_t i)const{return entries[i]();}
};
} // namespace refit
