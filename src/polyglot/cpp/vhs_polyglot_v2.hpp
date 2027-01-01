#ifndef VHS_POLYGLOT_V2_HPP
#define VHS_POLYGLOT_V2_HPP

#include "vhs_polyglot_v2.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>
#include <type_traits>

namespace vhs::polyglot::v2 {

using Status = vhs_polyglot_v2_status;
using Record = vhs_polyglot_record_v2;
using Negotiated = vhs_polyglot_negotiated_v2;

struct HostPolicy final {
    std::uint64_t granted_capabilities = 0;
    std::uint64_t allowed_effects = 0;
    std::uint64_t max_memory_bytes = 0;
    std::uint64_t max_execution_budget_us = 0;
};

struct ModuleSpec final {
    std::string_view module_id;
    std::string_view module_version;
    std::string_view language_id;
    std::string_view language_version;
    std::uint64_t required_capabilities = 0;
    std::uint64_t declared_effects = 0;
    std::uint64_t memory_limit_bytes = 0;
    std::uint64_t execution_budget_us = 0;
    bool restartable = false;
    bool deterministic = false;
};

static_assert(std::is_standard_layout_v<HostPolicy>);
static_assert(std::is_standard_layout_v<ModuleSpec>);
static_assert(std::is_standard_layout_v<Negotiated>);
static_assert(std::is_trivially_copyable_v<Record>);

inline vhs_polyglot_text_v2 text(std::string_view value) noexcept
{
    return {
        value.data(),
        static_cast<std::uint32_t>(value.size()),
        0u
    };
}

inline vhs_polyglot_host_policy_v2 native_policy(const HostPolicy& policy) noexcept
{
    vhs_polyglot_host_policy_v2 result{};
    result.struct_size = static_cast<std::uint32_t>(sizeof(result));
    result.abi_major = VHS_POLYGLOT_V2_ABI_MAJOR;
    result.abi_minor = VHS_POLYGLOT_V2_ABI_MINOR;
    result.granted_capabilities = policy.granted_capabilities;
    result.allowed_effects = policy.allowed_effects;
    result.max_memory_bytes = policy.max_memory_bytes;
    result.max_execution_budget_us = policy.max_execution_budget_us;
    return result;
}

inline Status native_module(
    const ModuleSpec& spec,
    vhs_polyglot_module_v2* result) noexcept
{
    if (result == nullptr) return VHS_POLYGLOT_V2_E_NULL_ARGUMENT;
    if (spec.module_id.size() > VHS_POLYGLOT_V2_MAX_MODULE_ID ||
        spec.module_version.size() > VHS_POLYGLOT_V2_MAX_VERSION ||
        spec.language_id.size() > VHS_POLYGLOT_V2_MAX_LANGUAGE_ID ||
        spec.language_version.size() > VHS_POLYGLOT_V2_MAX_VERSION) {
        return VHS_POLYGLOT_V2_E_INVALID_TEXT;
    }

    *result = {};
    result->struct_size = static_cast<std::uint32_t>(sizeof(*result));
    result->abi_major = VHS_POLYGLOT_V2_ABI_MAJOR;
    result->abi_minor = VHS_POLYGLOT_V2_ABI_MINOR;
    result->flags = VHS_POLYGLOT_V2_FLAG_USER_MODE_ONLY;
    if (spec.restartable) result->flags |= VHS_POLYGLOT_V2_FLAG_RESTARTABLE;
    if (spec.deterministic) result->flags |= VHS_POLYGLOT_V2_FLAG_DETERMINISTIC;
    result->module_id = text(spec.module_id);
    result->module_version = text(spec.module_version);
    result->language_id = text(spec.language_id);
    result->language_version = text(spec.language_version);
    result->required_capabilities = spec.required_capabilities;
    result->declared_effects = spec.declared_effects;
    result->memory_limit_bytes = spec.memory_limit_bytes;
    result->execution_budget_us = spec.execution_budget_us;
    return VHS_POLYGLOT_V2_OK;
}

inline Status validate_and_negotiate(
    const ModuleSpec& module,
    const HostPolicy& host,
    Negotiated* negotiated) noexcept
{
    if (negotiated == nullptr) return VHS_POLYGLOT_V2_E_NULL_ARGUMENT;

    vhs_polyglot_module_v2 raw_module{};
    const Status conversion = native_module(module, &raw_module);
    if (conversion != VHS_POLYGLOT_V2_OK) return conversion;

    const auto raw_host = native_policy(host);
    Negotiated result{};
    result.struct_size = static_cast<std::uint32_t>(sizeof(result));
    const Status status = vhs_polyglot_v2_validate_and_negotiate(
        &raw_module, &raw_host, &result);
    *negotiated = result;
    return status;
}

/*
 * Fixed-capacity C++ facade. Storage is embedded in the object; no heap
 * allocation occurs in the wrapper or the canonical C registry. Instances
 * are non-copyable because the native registry stores a pointer to this
 * object's embedded record array. The host must serialize all operations.
 */
template <std::size_t Capacity>
class Registry final {
    static_assert(Capacity > 0, "registry capacity must be positive");
    static_assert(Capacity <= VHS_POLYGLOT_V2_MAX_REGISTRY_ENTRIES,
                  "registry capacity exceeds the ABI limit");

public:
    Registry() = default;
    Registry(const Registry&) = delete;
    Registry& operator=(const Registry&) = delete;
    Registry(Registry&&) = delete;
    Registry& operator=(Registry&&) = delete;

    Status initialize(const HostPolicy& policy) noexcept
    {
        native_.struct_size = static_cast<std::uint32_t>(sizeof(native_));
        const auto raw_policy = native_policy(policy);
        return vhs_polyglot_v2_registry_init(
            &native_, records_.data(), static_cast<std::uint32_t>(Capacity),
            &raw_policy);
    }

    Status register_module(const ModuleSpec& module) noexcept
    {
        vhs_polyglot_module_v2 raw{};
        const Status conversion = native_module(module, &raw);
        if (conversion != VHS_POLYGLOT_V2_OK) return conversion;
        return vhs_polyglot_v2_registry_register(&native_, &raw);
    }

    Status find(std::string_view module_id, Record* result) const noexcept
    {
        if (result == nullptr) return VHS_POLYGLOT_V2_E_NULL_ARGUMENT;
        if (module_id.size() > VHS_POLYGLOT_V2_MAX_MODULE_ID)
            return VHS_POLYGLOT_V2_E_INVALID_TEXT;

        Record record{};
        record.struct_size = static_cast<std::uint32_t>(sizeof(record));
        const Status status = vhs_polyglot_v2_registry_find(
            &native_, module_id.data(),
            static_cast<std::uint32_t>(module_id.size()), &record);
        if (status == VHS_POLYGLOT_V2_OK) *result = record;
        return status;
    }

    Status at(std::uint32_t ordinal, Record* result) const noexcept
    {
        if (result == nullptr) return VHS_POLYGLOT_V2_E_NULL_ARGUMENT;
        Record record{};
        record.struct_size = static_cast<std::uint32_t>(sizeof(record));
        const Status status =
            vhs_polyglot_v2_registry_get_at(&native_, ordinal, &record);
        if (status == VHS_POLYGLOT_V2_OK) *result = record;
        return status;
    }

    Status unregister(std::string_view module_id) noexcept
    {
        if (module_id.size() > VHS_POLYGLOT_V2_MAX_MODULE_ID)
            return VHS_POLYGLOT_V2_E_INVALID_TEXT;
        return vhs_polyglot_v2_registry_unregister(
            &native_, module_id.data(),
            static_cast<std::uint32_t>(module_id.size()));
    }

    Status apply_policy(
        const HostPolicy& policy,
        std::uint32_t* removed_count) noexcept
    {
        if (removed_count == nullptr) return VHS_POLYGLOT_V2_E_NULL_ARGUMENT;
        const auto raw_policy = native_policy(policy);
        return vhs_polyglot_v2_registry_apply_policy(
            &native_, &raw_policy, removed_count);
    }

    std::uint32_t size() const noexcept
    {
        return vhs_polyglot_v2_registry_count(&native_);
    }

    void clear() noexcept
    {
        vhs_polyglot_v2_registry_clear(&native_);
    }

private:
    mutable vhs_polyglot_registry_v2 native_{};
    std::array<Record, Capacity> records_{};
};

} // namespace vhs::polyglot::v2

#endif
