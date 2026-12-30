#include "darknight/letter_functions.hpp"
#include <algorithm>
#include <string_view>
extern "C" int dn_resolve_letter_utf8(const char* utf8,dn_letter_info* output) noexcept{
 if(!utf8||!output)return -1;const auto info=darknight::letters::dispatch_utf8(utf8);if(!info)return 0;
 output->codepoint=static_cast<std::uint32_t>(info->codepoint);output->alphabet=static_cast<std::uint8_t>(info->alphabet);output->ordinal=info->ordinal;output->kind=static_cast<std::uint8_t>(info->kind);
 const auto copy=[](char* d,std::size_t cap,std::string_view v){const auto n=std::min(cap-1,v.size());std::copy_n(v.data(),n,d);d[n]='\0';};
 copy(output->utf8,sizeof(output->utf8),info->glyph);copy(output->name,sizeof(output->name),info->name);copy(output->transliteration,sizeof(output->transliteration),info->transliteration);return 1;
}
extern "C" int dn_analyze_utf8(const char* utf8,dn_letter_summary* output) noexcept{
 if(!utf8||!output)return -1;try{const auto a=darknight::letters::execute_text(utf8);*output={a.codepoints,a.letters,a.vowels,a.consonants,a.non_letters,a.invalid_utf8};return 0;}catch(...){return -1;}
}