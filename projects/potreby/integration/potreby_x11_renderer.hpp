#ifndef POTREBY_X11_RENDERER_HPP
#define POTREBY_X11_RENDERER_HPP

#include <dak/game/render.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <string>

namespace potreby {

struct X11RendererConfig {
    std::string title{"Potreby"};
    std::uint32_t width{1280U};
    std::uint32_t height{720U};
    std::size_t max_sprites{8192U};
};

struct MipLevelPixels {
    std::uint32_t width{};
    std::uint32_t height{};
    std::span<const std::uint8_t> bytes;
};

struct AtlasPagePixels {
    std::uint32_t page_id{};
    std::span<const MipLevelPixels> levels;
};

struct PalettePixels {
    std::uint32_t palette_id{};
    /* Exactly 256 RGBA8 entries. Transparent-page RGB must already be premultiplied. */
    std::span<const std::uint8_t> rgba;
};

struct X11Camera {
    float left{};
    float top{};
    float width{1280.0F};
    float height{720.0F};
    std::array<float, 4> clear_rgba{0.0F, 0.0F, 0.0F, 1.0F};
};

struct FramePacingStats {
    std::uint64_t frames_rendered{};
    double last_frame_ms{};
    double p50_frame_ms{};
    double p95_frame_ms{};
    double p99_frame_ms{};
};

class PotrebyX11Renderer final {
public:
    PotrebyX11Renderer() noexcept;
    ~PotrebyX11Renderer();

    PotrebyX11Renderer(const PotrebyX11Renderer &) = delete;
    PotrebyX11Renderer &operator=(const PotrebyX11Renderer &) = delete;
    PotrebyX11Renderer(PotrebyX11Renderer &&) noexcept;
    PotrebyX11Renderer &operator=(PotrebyX11Renderer &&) noexcept;

    bool create(const X11RendererConfig &config, std::string &error);
    bool uploadCatalog(
        const DakGameRenderCatalog &catalog,
        std::span<const AtlasPagePixels> pages,
        std::span<const PalettePixels> palettes,
        std::string &error
    );

    /* Upload one streamed page into its preallocated texture-array layer. */
    bool streamPage(
        const DakGameRenderPage &page,
        std::span<const MipLevelPixels> levels,
        std::string &error
    );
    /* Drop a streamed layer from the resident set and scrub its GPU texels. */
    bool evictPage(
        std::uint32_t texture_set_id,
        std::uint32_t texture_layer,
        std::string &error
    );

    /* Returns false after WM_DELETE_WINDOW or Escape. */
    bool pollEvents();

    /*
     * Consumes the exact instance/batch packet produced by
     * dak_game_render_build_frame. It performs no CPU-side vector growth:
     * reserve capacity is fixed by X11RendererConfig::max_sprites.
     */
    bool drawFrame(
        std::span<const DakGameSpriteInstance> instances,
        std::span<const DakGameRenderBatch> batches,
        const X11Camera &camera,
        std::string &error
    );

    /*
     * Host-loop entry point: build the canonical DAK instance/batch packet and
     * immediately submit it to GLX. The caller owns all scratch/output buffers.
     * A DAK capacity error is returned in game_status_out so the host can grow
     * storage outside its simulation tick and retry the same scene snapshot.
     */
    bool buildAndDrawFrame(
        const DakGameRenderCatalog &catalog,
        const DakGameRenderConfig &config,
        const DakGameRenderSprite *sprites,
        std::size_t sprite_count,
        DakGameRenderSortKey *sort_keys,
        std::size_t sort_capacity,
        DakGameRenderSortKey *sort_scratch,
        std::size_t scratch_capacity,
        DakGameSpriteInstance *instances,
        std::size_t instance_capacity,
        DakGameRenderBatch *batches,
        std::size_t batch_capacity,
        DakGameRenderReport &report_out,
        const X11Camera &camera,
        DakGameStatus &game_status_out,
        std::string &error
    );

    /* Read the presented front buffer into tightly packed RGBA8, bottom row first. */
    bool captureRgba(std::span<std::uint8_t> output, std::string &error) const;
    bool writePpm(const std::string &path, std::string &error) const;

    FramePacingStats framePacing() const;
    std::string rendererName() const;
    std::uint32_t width() const noexcept;
    std::uint32_t height() const noexcept;
    bool isOpen() const noexcept;
    void close() noexcept;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace potreby

#endif
