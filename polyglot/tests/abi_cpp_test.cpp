#include "vhs_polyglot.hpp"
#include "vhs_polyglot_v2.hpp"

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

    using namespace vhs::polyglot::v2;
    const HostPolicy host{
        VHS_POLYGLOT_V2_CAP_FILE_READ | VHS_POLYGLOT_V2_CAP_UI_RENDER,
        VHS_POLYGLOT_V2_EFFECT_READ_STORAGE | VHS_POLYGLOT_V2_EFFECT_UI_RENDER,
        UINT64_C(16) * 1024u * 1024u,
        500000u
    };
    const ModuleSpec module{
        "ivan-vhs.dak.cpp.facade",
        "1.0.0",
        "rust",
        "1.0",
        VHS_POLYGLOT_V2_CAP_FILE_READ,
        VHS_POLYGLOT_V2_EFFECT_READ_STORAGE,
        UINT64_C(2) * 1024u * 1024u,
        100000u,
        true,
        true
    };

    Negotiated negotiated{};
    if (validate_and_negotiate(module, host, &negotiated) != VHS_POLYGLOT_V2_OK)
        return 3;
    if (negotiated.admitted_capabilities != module.required_capabilities)
        return 4;

    Registry<4> registry;
    if (registry.initialize(host) != VHS_POLYGLOT_V2_OK) return 5;
    if (registry.register_module(module) != VHS_POLYGLOT_V2_OK) return 6;
    if (registry.size() != 1u) return 7;

    Record found{};
    if (registry.find(module.module_id, &found) != VHS_POLYGLOT_V2_OK)
        return 8;
    if (std::string_view(found.language_id) != "rust") return 9;
    if (registry.at(0u, &found) != VHS_POLYGLOT_V2_OK) return 10;

    HostPolicy reduced = host;
    reduced.granted_capabilities = 0u;
    reduced.allowed_effects = 0u;
    std::uint32_t removed = 0u;
    if (registry.apply_policy(reduced, &removed) != VHS_POLYGLOT_V2_OK)
        return 11;
    if (removed != 1u || registry.size() != 0u) return 12;

    registry.clear();
    if (vhs_polyglot_v2_abi_major() != 2u) return 13;
    if (vhs_polyglot_v2_abi_minor() != 0u) return 14;
    return 0;
}
