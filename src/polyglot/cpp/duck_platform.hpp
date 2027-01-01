#ifndef DUCK_PLATFORM_HPP
#define DUCK_PLATFORM_HPP

#include "duck_platform_abi.h"

#include <cstdint>
#include <string>
#include <utility>

namespace duck::platform {

class Module final {
public:
    Module(std::string id, std::string version,
           std::uint64_t required = 0u, std::uint64_t optional = 0u,
           std::uint32_t flags = DUCK_PLATFORM_MODULE_HOSTED)
        : id_(std::move(id)), version_(std::move(version)),
          required_(required), optional_(optional), flags_(flags) {}

    [[nodiscard]] duck_platform_module_v2 descriptor() const noexcept
    {
        const bool lengths_valid = !id_.empty() && id_.size() <= DUCK_PLATFORM_MODULE_ID_MAX &&
            !version_.empty() && version_.size() <= DUCK_PLATFORM_MODULE_VERSION_MAX;
        return {
            DUCK_PLATFORM_ABI_VERSION,
            static_cast<std::uint32_t>(sizeof(duck_platform_module_v2)),
            lengths_valid ? id_.data() : nullptr,
            lengths_valid ? static_cast<std::uint32_t>(id_.size()) : 0u,
            lengths_valid ? version_.data() : nullptr,
            lengths_valid ? static_cast<std::uint32_t>(version_.size()) : 0u,
            required_, optional_, flags_, 0u
        };
    }

    [[nodiscard]] duck_platform_status validate() const noexcept
    {
        const auto value = descriptor();
        return duck_platform_validate_module_v2(&value);
    }

    [[nodiscard]] duck_platform_status authorize(
        std::uint64_t granted, std::uint64_t &enabled_optional) const noexcept
    {
        const auto value = descriptor();
        return duck_platform_authorize_module_v2(&value, granted, &enabled_optional);
    }

private:
    std::string id_;
    std::string version_;
    std::uint64_t required_;
    std::uint64_t optional_;
    std::uint32_t flags_;
};

} // namespace duck::platform

#endif
