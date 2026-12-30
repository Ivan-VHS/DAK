#include "component_host.hpp"

namespace duck::runtime {

duck_component_status ComponentHost::start(std::uint32_t id) noexcept
{
    return duck_component_start(&runtime_, id);
}

duck_component_status ComponentHost::stop(std::uint32_t id) noexcept
{
    return duck_component_stop(&runtime_, id);
}

duck_component_status ComponentHost::unregister(std::uint32_t id) noexcept
{
    return duck_component_unregister(&runtime_, id);
}

duck_component_status ComponentHost::query(
    std::uint32_t id, duck_component_state& state, std::uint64_t& generation
) const noexcept
{
    return duck_component_query(&runtime_, id, &state, &generation);
}

} // namespace duck::runtime
