#ifndef DUCK_MORA_SESSION_HPP
#define DUCK_MORA_SESSION_HPP

#include <cstdint>
#include <string>
#include <vector>

namespace duck::mora {

struct Rect {
    std::int32_t x{};
    std::int32_t y{};
    std::uint32_t width{};
    std::uint32_t height{};
};

struct Window {
    std::uint64_t id{};
    std::uint32_t workspace{};
    std::uint64_t z_order{};
    Rect bounds{};
    bool visible{};
    std::string title;
};

enum class Status {
    ok,
    invalid_argument,
    not_found,
    capacity,
    invalid_workspace
};

class Session final {
public:
    static constexpr std::size_t max_windows = 128;
    static constexpr std::uint32_t max_workspaces = 16;

    Status create_window(std::string title, Rect bounds, std::uint32_t workspace,
                         std::uint64_t& id);
    Status close_window(std::uint64_t id);
    Status focus_window(std::uint64_t id);
    Status move_window(std::uint64_t id, Rect bounds);
    Status move_to_workspace(std::uint64_t id, std::uint32_t workspace);
    Status switch_workspace(std::uint32_t workspace);
    const Window* find_window(std::uint64_t id) const noexcept;
    const std::vector<Window>& windows() const noexcept { return windows_; }
    std::uint32_t active_workspace() const noexcept { return active_workspace_; }
    std::uint64_t focused_window() const noexcept { return focused_window_; }

private:
    std::vector<Window> windows_;
    std::uint32_t active_workspace_{0};
    std::uint64_t focused_window_{0};
    std::uint64_t next_window_id_{1};
    std::uint64_t next_z_order_{1};
    void refresh_visibility() noexcept;
};

} // namespace duck::mora

#endif
