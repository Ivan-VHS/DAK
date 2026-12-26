#include "vhs_polyglot.hpp"
#include "vhs_polyglot_v2.h"

#include <type_traits>

static_assert(std::is_standard_layout_v<vhs_polyglot_module_v1>);
static_assert(std::is_trivially_copyable_v<vhs_polyglot_module_v1>);
static_assert(std::is_standard_layout_v<vhs_polyglot_module_v2>);
static_assert(std::is_trivially_copyable_v<vhs_polyglot_module_v2>);
static_assert(std::is_standard_layout_v<vhs_polyglot_host_policy_v2>);
static_assert(std::is_trivially_copyable_v<vhs_polyglot_host_policy_v2>);

int main()
{
    const vhs::polyglot::Module good{"vhs.polyglot.cpp-smoke", "1.0.0"};
    if (good.validate() != VHS_POLYGLOT_OK) return 1;

    const vhs::polyglot::Module bad{"", "1.0.0"};
    if (bad.validate() != VHS_POLYGLOT_E_EMPTY_MODULE_ID) return 2;

    if (vhs_polyglot_v2_abi_major() != 2u) return 3;
    if (vhs_polyglot_v2_abi_minor() != 0u) return 4;
    return 0;
}
