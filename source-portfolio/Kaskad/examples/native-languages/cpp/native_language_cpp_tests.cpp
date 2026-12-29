#include "ivhs_native.h"
#include <cstdint>
#include <iostream>
#include <limits>
#include <optional>
namespace { [[nodiscard]] std::optional<std::int32_t> add(std::int32_t a,std::int32_t b) noexcept {std::int32_t v{};if(!ivhs_checked_add_i32(a,b,&v))return std::nullopt;return v;} }
int main(){const auto p=add(19,23),n=add(-8,3),o=add(std::numeric_limits<std::int32_t>::max(),1);if(!p||*p!=42)return 1;if(!n||*n!=-5)return 2;if(o)return 3;std::cout<<"C++20 / C ABI interoperability: PASS\n";return 0;}
