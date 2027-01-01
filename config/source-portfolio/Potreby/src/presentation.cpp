#include "potreby/presentation.hpp"

#include <algorithm>
#include <limits>
#include <stdexcept>

namespace potreby {

PixelCanvas::PixelCanvas(std::uint32_t width, std::uint32_t height)
    : width_{width}, height_{height} {
    if (width == 0 || height == 0) {
        throw std::invalid_argument("pixel canvas dimensions must be positive");
    }
    const std::uint64_t count = static_cast<std::uint64_t>(width) * height;
    if (count > std::numeric_limits<std::size_t>::max()) {
        throw std::length_error("pixel canvas dimensions are too large");
    }
    pixels_.resize(static_cast<std::size_t>(count));
    clear();
}

void PixelCanvas::clear(std::uint32_t rgba) noexcept {
    std::fill(pixels_.begin(), pixels_.end(), rgba);
}

void PixelCanvas::set_pixel(std::uint32_t x, std::uint32_t y, std::uint32_t rgba) {
    if (x >= width_ || y >= height_) throw std::out_of_range("pixel coordinate out of bounds");
    pixels_[static_cast<std::size_t>(y) * width_ + x] = rgba;
}

std::uint32_t PixelCanvas::pixel(std::uint32_t x, std::uint32_t y) const {
    if (x >= width_ || y >= height_) throw std::out_of_range("pixel coordinate out of bounds");
    return pixels_[static_cast<std::size_t>(y) * width_ + x];
}

std::uint32_t PixelCanvas::width() const noexcept { return width_; }
std::uint32_t PixelCanvas::height() const noexcept { return height_; }

CameraLayer helios_44m_layer() noexcept {
    return CameraLayer{"helios_44m", 20, 255, LensProfile::Helios44M};
}

CameraLayer industar_50_layer() noexcept {
    return CameraLayer{"industar_50", 21, 255, LensProfile::Industar50};
}

void apply_optical_pass(PixelCanvas& canvas, const OpticalPassConfig& config) noexcept {
    if (!config.enabled || canvas.width() < 2 || canvas.height() < 2) return;

    // A restrained, integer-only vignette. Disabled by default to preserve the
    // authored pixel palette and avoid an implicit blur/resampling pass.
    const std::uint32_t width = canvas.width();
    const std::uint32_t height = canvas.height();
    const std::uint32_t center_x = (width - 1U) / 2U;
    const std::uint32_t center_y = (height - 1U) / 2U;
    const std::uint32_t max_x = std::max(1U, center_x);
    const std::uint32_t max_y = std::max(1U, center_y);
    const std::uint32_t strength = config.profile == LensProfile::Helios44M ? 18U : 30U;

    for (std::uint32_t y = 0; y < height; ++y) {
        for (std::uint32_t x = 0; x < width; ++x) {
            const std::uint32_t dx = x > center_x ? x - center_x : center_x - x;
            const std::uint32_t dy = y > center_y ? y - center_y : center_y - y;
            const std::uint32_t nx = (dx * 255U) / max_x;
            const std::uint32_t ny = (dy * 255U) / max_y;
            const std::uint32_t radial = std::min(255U, (nx * nx + ny * ny) / 255U);
            const std::uint32_t attenuation = (radial * strength) / 255U;
            const std::uint32_t source = canvas.pixel(x, y);
            const std::uint32_t red = ((source >> 24U) & 0xffU) * (255U - attenuation) / 255U;
            const std::uint32_t green = ((source >> 16U) & 0xffU) * (255U - attenuation) / 255U;
            const std::uint32_t blue = ((source >> 8U) & 0xffU) * (255U - attenuation) / 255U;
            const std::uint32_t alpha = source & 0xffU;
            const std::uint32_t result = (red << 24U) | (green << 16U) | (blue << 8U) | alpha;
            canvas.set_pixel(x, y, result);
        }
    }
}

HudSnapshot make_hud_snapshot(const CombatSimulation& simulation) {
    const FighterView one = simulation.player_one();
    const FighterView two = simulation.player_two();
    return HudSnapshot{
        simulation.current_frame(),
        HudFighter{one.name, one.health, one.max_health, one.state},
        HudFighter{two.name, two.health, two.max_health, two.state},
        simulation.round_over()
    };
}

} // namespace potreby
