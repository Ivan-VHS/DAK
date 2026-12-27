#include "darknight/letter_functions.hpp"
#include <cstdlib>
#include <iostream>
#include <set>
#include <string>
void check(bool ok,const char* m){if(!ok){std::cerr<<"FAIL: "<<m<<'\n';std::exit(1);}}
int main(){using namespace darknight::letters;
check(all_letter_functions.size()==59,"59 functions");std::set<Function> fs(all_letter_functions.begin(),all_letter_functions.end());check(fs.size()==59,"unique function pointers");
std::set<char32_t> cps;std::size_t la=0,cy=0;for(auto fn:all_letter_functions){auto x=fn();cps.insert(x.codepoint);if(x.alphabet==Alphabet::latin)++la;else ++cy;}check(cps.size()==59&&la==26&&cy==33,"alphabet integrity");
check(dispatch(U'A').has_value()&&dispatch(U'я').has_value(),"case dispatch");check(dispatch(U'Ё')->transliteration=="yo","Yo");check(!dispatch(U'!'),"punctuation");
check(dispatch_utf8("Ж")->transliteration=="zh"&&!dispatch_utf8("Жа"),"UTF-8 dispatch");
auto a=execute_text("Тёмная ночь, Basta! 42");check(a.letters==15,"letter calls");check(a.vowels+a.consonants==a.letters,"classification");check(a.non_letters==7&&a.invalid_utf8==0,"nonletters");check(a.calls.size()==a.codepoints,"call records");
const std::string bad("\xF0\x28\x8C\x28",4);auto b=execute_text(bad);check(b.invalid_utf8==2,"bad UTF-8");
dn_letter_info i{};check(dn_resolve_letter_utf8("Я",&i)==1&&i.ordinal==33,"C lookup");check(std::string(i.transliteration)=="ya","C metadata");dn_letter_summary s{};check(dn_analyze_utf8("abc",&s)==0&&s.letters==3&&s.vowels==1&&s.consonants==2,"C analysis");check(dn_resolve_letter_utf8(nullptr,&i)==-1&&dn_analyze_utf8(nullptr,&s)==-1,"C guards");
std::cout<<"PASS: 59 unique functions; UTF-8; C ABI; malformed input\n";
}