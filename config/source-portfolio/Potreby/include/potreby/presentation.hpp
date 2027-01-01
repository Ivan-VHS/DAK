#pragma once

#include "potreby/combat_simulation.hpp"

#include <cstdint>
#include <string_view>
#include <vector>

namespace potreby {

class PixelCanvas final {
public:
    PixelCanvas(std::uint32_t width, std::uint32_t height);
    void clear(std::uint32_t rgba = 0x000000ffU) noexcept;
    void set_pixel(std::uint32_t x, std::uint32_t y, std::uint32_t rgba);
    [[nodiscard]] std::uint32_t pixel(std::uint32_t x, std::uint32_t y) const;
    [[nodiscard]] std::uint32_t width() const noexcept;
    [[nodiscard]] std::uint32_t height() const noexcept;

private:
    std::uint32_t width_;
    std::uint32_t height_;
    std::vector<std::uint32_t> pixels_;
};

enum class LensProfile : std::uint8_t { Helios44M, Industar50 };

struct CameraLayer {
    std::string_view id;
    std::int16_t z_order = 0;
    std::uint8_t opacity = 255;
    LensProfile lens = LensProfile::Helios44M;
};

struct OpticalPassConfig {
    bool enabled = false;
    LensProfile profile = LensProfile::Helios44M;
};

[[nodiscard]] CameraLayer helios_44m_layer() noexcept;
[[nodiscard]] CameraLayer industar_50_layer() noexcept;
void apply_optical_pass(PixelCanvas& canvas, const OpticalPassConfig& config) noexcept;

struct HudFighter {
    std::string name;
    std::int32_t health = 0;
    std::int32_t max_health = 0;
    FighterState state = FighterState::Neutral;
};

struct HudSnapshot {
    Tick tick = 0;
    HudFighter player_one;
    HudFighter player_two;
    bool round_over = false;
};


[[nodiscard]] HudSnapshot make_hud_snapshot(const CombatSimulation& simulation);

} // namespace potreby
