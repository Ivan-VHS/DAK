#include "duck_platform.hpp"

#include <cstdint>
#include <type_traits>

static_assert(std::is_standard_layout_v<duck_platform_module_v2>);
static_assert(std::is_trivially_copyable_v<duck_platform_module_v2>);

int main()
{
    const duck::platform::Module accepted{
        "duck.mora.widgets", "1.0.0", UINT64_C(0x01), UINT64_C(0x06)};
    std::uint64_t enabled = 0u;
    if (accepted.validate() != DUCK_PLATFORM_OK) return 1;
    if (accepted.authorize(UINT64_C(0x03), enabled) != DUCK_PLATFORM_OK) return 2;
    if (enabled != UINT64_C(0x02)) return 3;

    const duck::platform::Module denied{
        "duck.mora.widgets", "1.0.0", UINT64_C(0x08), 0u};
    if (denied.authorize(UINT64_C(0x01), enabled) !=
        DUCK_PLATFORM_E_CAPABILITY_DENIED) return 4;

    const duck::platform::Module invalid{"../escape", "1.0.0"};
    return invalid.validate() == DUCK_PLATFORM_E_INVALID_MODULE_ID ? 0 : 5;
}
