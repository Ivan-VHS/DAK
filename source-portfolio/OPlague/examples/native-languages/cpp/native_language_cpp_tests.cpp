#include "ivhs_native.h"
#include <cstdint>
#include <iostream>
#include <limits>
#include <optional>
namespace {
[[nodiscard]] std::optional<std::int32_t> checked_add_i32(std::int32_t lhs,std::int32_t rhs) noexcept { std::int32_t out{}; if(!ivhs_checked_add_i32(lhs,rhs,&out)) return std::nullopt; return out; }
}
int main(){ const auto a=checked_add_i32(19,23); const auto b=checked_add_i32(-8,3); const auto c=checked_add_i32(std::numeric_limits<std::int32_t>::max(),1); if(!a||*a!=42)return 1; if(!b||*b!=-5)return 2; if(c)return 3; std::cout<<"C++20 / C ABI interoperability: PASS\n"; return 0; }
