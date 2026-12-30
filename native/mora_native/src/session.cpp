#include "mora/session.hpp"

#include <algorithm>
#include <utility>

namespace duck::mora {

void Session::refresh_visibility() noexcept
{
    for (auto& window : windows_) {
        window.visible = window.workspace == active_workspace_;
    }
}

const Window* Session::find_window(std::uint64_t id) const noexcept
{
    const auto found = std::find_if(windows_.begin(), windows_.end(),
        [id](const Window& window) { return window.id == id; });
    return found == windows_.end() ? nullptr : &*found;
}

Status Session::create_window(std::string title, Rect bounds, std::uint32_t workspace,
                              std::uint64_t& id)
{
    id = 0;
    if (title.empty() || title.size() > 255 || bounds.width == 0 || bounds.height == 0 ||
        workspace >= max_workspaces) return Status::invalid_argument;
    if (windows_.size() >= max_windows) return Status::capacity;
    if (next_window_id_ == 0 || next_z_order_ == 0) return Status::capacity;

    Window window;
    window.id = next_window_id_++;
    window.workspace = workspace;
    window.z_order = next_z_order_++;
    window.bounds = bounds;
    window.visible = workspace == active_workspace_;
    window.title = std::move(title);
    id = window.id;
    windows_.push_back(std::move(window));
    return Status::ok;
}

Status Session::close_window(std::uint64_t id)
{
    const auto found = std::find_if(windows_.begin(), windows_.end(),
        [id](const Window& window) { return window.id == id; });
    if (found == windows_.end()) return Status::not_found;
    if (focused_window_ == id) focused_window_ = 0;
    windows_.erase(found);
    return Status::ok;
}

Status Session::focus_window(std::uint64_t id)
{
    auto found = std::find_if(windows_.begin(), windows_.end(),
        [id](const Window& window) { return window.id == id; });
    if (found == windows_.end()) return Status::not_found;
    if (found->workspace != active_workspace_) return Status::invalid_workspace;
    if (next_z_order_ == 0) return Status::capacity;
    focused_window_ = id;
    found->z_order = next_z_order_++;
    return Status::ok;
}

Status Session::move_window(std::uint64_t id, Rect bounds)
{
    auto found = std::find_if(windows_.begin(), windows_.end(),
        [id](const Window& window) { return window.id == id; });
    if (found == windows_.end()) return Status::not_found;
    if (bounds.width == 0 || bounds.height == 0) return Status::invalid_argument;
    found->bounds = bounds;
    return Status::ok;
}

Status Session::move_to_workspace(std::uint64_t id, std::uint32_t workspace)
{
    auto found = std::find_if(windows_.begin(), windows_.end(),
        [id](const Window& window) { return window.id == id; });
    if (found == windows_.end()) return Status::not_found;
    if (workspace >= max_workspaces) return Status::invalid_workspace;
    found->workspace = workspace;
    found->visible = workspace == active_workspace_;
    if (!found->visible && focused_window_ == id) focused_window_ = 0;
    return Status::ok;
}

Status Session::switch_workspace(std::uint32_t workspace)
{
    if (workspace >= max_workspaces) return Status::invalid_workspace;
    active_workspace_ = workspace;
    focused_window_ = 0;
    refresh_visibility();
    return Status::ok;
}

} // namespace duck::mora
