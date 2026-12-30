#pragma once
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
namespace darknight::letters {
enum class Alphabet : std::uint8_t { latin=1, cyrillic=2 };
enum class Kind : std::uint8_t { vowel=1, consonant=2 };
struct Info { char32_t codepoint; std::string_view glyph,name,transliteration; Alphabet alphabet; std::uint8_t ordinal; Kind kind; };
using Function=Info(*)() noexcept;
struct Invocation { std::size_t byte_offset{}; std::string glyph; std::optional<Info> letter; };
struct Analysis { std::size_t codepoints{},letters{},vowels{},consonants{},non_letters{},invalid_utf8{}; std::vector<Invocation> calls; };
#define DN_LETTER(fn,cp,glyph,label,latin,alphabet,order,kind) inline Info fn() noexcept{return {cp,glyph,label,latin,alphabet,order,kind};}
#define DN_LATIN(fn,cp,glyph,order,kind) DN_LETTER(fn,cp,glyph,"Latin " glyph,glyph,Alphabet::latin,order,kind)
#define DN_CYR(fn,cp,glyph,label,latin,order,kind) DN_LETTER(fn,cp,glyph,label,latin,Alphabet::cyrillic,order,kind)
DN_LATIN(letter_A,U'A',"A",1,Kind::vowel) DN_LATIN(letter_B,U'B',"B",2,Kind::consonant)
DN_LATIN(letter_C,U'C',"C",3,Kind::consonant) DN_LATIN(letter_D,U'D',"D",4,Kind::consonant)
DN_LATIN(letter_E,U'E',"E",5,Kind::vowel) DN_LATIN(letter_F,U'F',"F",6,Kind::consonant)
DN_LATIN(letter_G,U'G',"G",7,Kind::consonant) DN_LATIN(letter_H,U'H',"H",8,Kind::consonant)
DN_LATIN(letter_I,U'I',"I",9,Kind::vowel) DN_LATIN(letter_J,U'J',"J",10,Kind::consonant)
DN_LATIN(letter_K,U'K',"K",11,Kind::consonant) DN_LATIN(letter_L,U'L',"L",12,Kind::consonant)
DN_LATIN(letter_M,U'M',"M",13,Kind::consonant) DN_LATIN(letter_N,U'N',"N",14,Kind::consonant)
DN_LATIN(letter_O,U'O',"O",15,Kind::vowel) DN_LATIN(letter_P,U'P',"P",16,Kind::consonant)
DN_LATIN(letter_Q,U'Q',"Q",17,Kind::consonant) DN_LATIN(letter_R,U'R',"R",18,Kind::consonant)
DN_LATIN(letter_S,U'S',"S",19,Kind::consonant) DN_LATIN(letter_T,U'T',"T",20,Kind::consonant)
DN_LATIN(letter_U,U'U',"U",21,Kind::vowel) DN_LATIN(letter_V,U'V',"V",22,Kind::consonant)
DN_LATIN(letter_W,U'W',"W",23,Kind::consonant) DN_LATIN(letter_X,U'X',"X",24,Kind::consonant)
DN_LATIN(letter_Y,U'Y',"Y",25,Kind::consonant) DN_LATIN(letter_Z,U'Z',"Z",26,Kind::consonant)
DN_CYR(letter_A_c,U'А',"А","Кириллическая А","a",1,Kind::vowel)
DN_CYR(letter_Be,U'Б',"Б","Кириллическая Б","b",2,Kind::consonant)
DN_CYR(letter_Ve,U'В',"В","Кириллическая В","v",3,Kind::consonant)
DN_CYR(letter_Ge,U'Г',"Г","Кириллическая Г","g",4,Kind::consonant)
DN_CYR(letter_De,U'Д',"Д","Кириллическая Д","d",5,Kind::consonant)
DN_CYR(letter_E_c,U'Е',"Е","Кириллическая Е","e",6,Kind::vowel)
DN_CYR(letter_Yo,U'Ё',"Ё","Кириллическая Ё","yo",7,Kind::vowel)
DN_CYR(letter_Zhe,U'Ж',"Ж","Кириллическая Ж","zh",8,Kind::consonant)
DN_CYR(letter_Ze,U'З',"З","Кириллическая З","z",9,Kind::consonant)
DN_CYR(letter_I_c,U'И',"И","Кириллическая И","i",10,Kind::vowel)
DN_CYR(letter_ShortI,U'Й',"Й","Кириллическая Й","y",11,Kind::consonant)
DN_CYR(letter_Ka,U'К',"К","Кириллическая К","k",12,Kind::consonant)
DN_CYR(letter_El,U'Л',"Л","Кириллическая Л","l",13,Kind::consonant)
DN_CYR(letter_Em,U'М',"М","Кириллическая М","m",14,Kind::consonant)
DN_CYR(letter_En,U'Н',"Н","Кириллическая Н","n",15,Kind::consonant)
DN_CYR(letter_O_c,U'О',"О","Кириллическая О","o",16,Kind::vowel)
DN_CYR(letter_Pe,U'П',"П","Кириллическая П","p",17,Kind::consonant)
DN_CYR(letter_Er,U'Р',"Р","Кириллическая Р","r",18,Kind::consonant)
DN_CYR(letter_Es,U'С',"С","Кириллическая С","s",19,Kind::consonant)
DN_CYR(letter_Te,U'Т',"Т","Кириллическая Т","t",20,Kind::consonant)
DN_CYR(letter_U_c,U'У',"У","Кириллическая У","u",21,Kind::vowel)
DN_CYR(letter_Ef,U'Ф',"Ф","Кириллическая Ф","f",22,Kind::consonant)
DN_CYR(letter_Ha,U'Х',"Х","Кириллическая Х","kh",23,Kind::consonant)
DN_CYR(letter_Tse,U'Ц',"Ц","Кириллическая Ц","ts",24,Kind::consonant)
DN_CYR(letter_Che,U'Ч',"Ч","Кириллическая Ч","ch",25,Kind::consonant)
DN_CYR(letter_Sha,U'Ш',"Ш","Кириллическая Ш","sh",26,Kind::consonant)
DN_CYR(letter_Shcha,U'Щ',"Щ","Кириллическая Щ","shch",27,Kind::consonant)
DN_CYR(letter_Hard,U'Ъ',"Ъ","Твёрдый знак","\x60",28,Kind::consonant)
DN_CYR(letter_Yeru,U'Ы',"Ы","Кириллическая Ы","y",29,Kind::vowel)
DN_CYR(letter_Soft,U'Ь',"Ь","Мягкий знак","'",30,Kind::consonant)
DN_CYR(letter_Eh,U'Э',"Э","Кириллическая Э","e",31,Kind::vowel)
DN_CYR(letter_Yu,U'Ю',"Ю","Кириллическая Ю","yu",32,Kind::vowel)
DN_CYR(letter_Ya,U'Я',"Я","Кириллическая Я","ya",33,Kind::vowel)
#undef DN_LATIN
#undef DN_CYR
#undef DN_LETTER
inline constexpr std::array<Function,59> all_letter_functions={
letter_A,letter_B,letter_C,letter_D,letter_E,letter_F,letter_G,letter_H,letter_I,letter_J,letter_K,letter_L,letter_M,letter_N,letter_O,letter_P,letter_Q,letter_R,letter_S,letter_T,letter_U,letter_V,letter_W,letter_X,letter_Y,letter_Z,
letter_A_c,letter_Be,letter_Ve,letter_Ge,letter_De,letter_E_c,letter_Yo,letter_Zhe,letter_Ze,letter_I_c,letter_ShortI,letter_Ka,letter_El,letter_Em,letter_En,letter_O_c,letter_Pe,letter_Er,letter_Es,letter_Te,letter_U_c,letter_Ef,letter_Ha,letter_Tse,letter_Che,letter_Sha,letter_Shcha,letter_Hard,letter_Yeru,letter_Soft,letter_Eh,letter_Yu,letter_Ya};
inline char32_t lowercase(char32_t cp) noexcept {if(cp>=U'A'&&cp<=U'Z')return cp+0x20;if(cp>=U'А'&&cp<=U'Я')return cp+0x20;return cp==U'Ё'?U'ё':cp;}
struct Decoded{char32_t cp{};std::size_t width{1};bool valid{};};
inline Decoded decode_one(std::string_view s,std::size_t at) noexcept{
 if(at>=s.size())return{0,0,false};const auto b0=static_cast<unsigned char>(s[at]);if(b0<0x80)return{b0,1,true};
 std::size_t n=0;char32_t cp=0;if((b0&0xE0)==0xC0){n=2;cp=b0&0x1F;}else if((b0&0xF0)==0xE0){n=3;cp=b0&0x0F;}else if((b0&0xF8)==0xF0){n=4;cp=b0&0x07;}else return{0,1,false};
 if(at+n>s.size())return{0,1,false};for(std::size_t i=1;i<n;++i){auto b=static_cast<unsigned char>(s[at+i]);if((b&0xC0)!=0x80)return{0,1,false};cp=(cp<<6)|(b&0x3F);}
 if((n==2&&cp<0x80)||(n==3&&cp<0x800)||(n==4&&cp<0x10000)||cp>0x10FFFF||(cp>=0xD800&&cp<=0xDFFF))return{0,1,false};return{cp,n,true};
}
inline std::optional<Info> dispatch(char32_t cp) noexcept{cp=lowercase(cp);for(auto fn:all_letter_functions){auto info=fn();if(lowercase(info.codepoint)==cp)return info;}return std::nullopt;}
inline std::optional<Info> dispatch_utf8(std::string_view s) noexcept{if(s.empty())return std::nullopt;auto d=decode_one(s,0);if(!d.valid||d.width!=s.size())return std::nullopt;return dispatch(d.cp);}
inline Analysis execute_text(std::string_view s){Analysis out;std::size_t at=0;while(at<s.size()){auto d=decode_one(s,at);++out.codepoints;Invocation call;call.byte_offset=at;if(!d.valid){++out.invalid_utf8;++out.non_letters;call.glyph.assign(1,s[at]);out.calls.push_back(std::move(call));++at;continue;}call.glyph.assign(s.substr(at,d.width));call.letter=dispatch(d.cp);if(call.letter){++out.letters;if(call.letter->kind==Kind::vowel)++out.vowels;else ++out.consonants;}else ++out.non_letters;out.calls.push_back(std::move(call));at+=d.width;}return out;}
} // namespace darknight::letters
extern "C" {
struct dn_letter_info{std::uint32_t codepoint;std::uint8_t alphabet,ordinal,kind;char utf8[5],name[64],transliteration[8];};
struct dn_letter_summary{std::size_t codepoints,letters,vowels,consonants,non_letters,invalid_utf8;};
int dn_resolve_letter_utf8(const char* utf8,dn_letter_info* output) noexcept;
int dn_analyze_utf8(const char* utf8,dn_letter_summary* output) noexcept;
}