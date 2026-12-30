#ifndef DUCK_COMPONENT_HOST_HPP
#define DUCK_COMPONENT_HOST_HPP

#include "duck_component_runtime.h"

#include <cstdint>

namespace duck::runtime {

class ComponentHost final {
public:
    explicit ComponentHost(duck_component_runtime& runtime) noexcept : runtime_(runtime) {}
    duck_component_status start(std::uint32_t id) noexcept;
    duck_component_status stop(std::uint32_t id) noexcept;
    duck_component_status unregister(std::uint32_t id) noexcept;
    duck_component_status query(
        std::uint32_t id, duck_component_state& state, std::uint64_t& generation
    ) const noexcept;

private:
    duck_component_runtime& runtime_;
};

} // namespace duck::runtime

#endif
