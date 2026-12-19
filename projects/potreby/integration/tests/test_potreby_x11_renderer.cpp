#include "potreby_x11_renderer.hpp"

#include <array>
#include <cassert>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <span>
#include <string>
#include <vector>

namespace {

constexpr std::int32_t kQ16 = INT32_C(65536);

DakGameRenderSprite make_sprite(
    std::uint64_t asset,
    std::uint16_t blend,
    std::int32_t layer,
    std::uint64_t order
) {
    DakGameRenderSprite sprite{};
    sprite.asset_id = asset;
    sprite.scale_x_q16 = 32 * kQ16;
    sprite.scale_y_q16 = 32 * kQ16;
    sprite.local_scale_x_q16 = kQ16;
    sprite.local_scale_y_q16 = kQ16;
    sprite.tint_argb = UINT32_C(0xffffffff);
    sprite.blend_mode = blend;
    sprite.sampler = DAK_RENDER_NEAREST;
    sprite.layer = layer;
    sprite.stable_order = order;
    return sprite;
}

} // namespace

int main(int argc, char **argv) {
    using namespace potreby;

    DakGameRenderPage pages[3]{};
    pages[0].page_id = 1U;
    pages[0].texture_set_id = 1U;
    pages[0].texture_layer = 0U;
    pages[0].width = 2U;
    pages[0].height = 2U;
    pages[0].mip_levels = 1U;
    pages[0].alpha_mode = DAK_RENDER_ALPHA_OPAQUE;
    pages[0].pixel_format = DAK_RENDER_PIXEL_RGBA8;
    pages[0].resident = 1U;

    pages[1].page_id = 2U;
    pages[1].texture_set_id = 2U;
    pages[1].texture_layer = 0U;
    pages[1].width = 2U;
    pages[1].height = 2U;
    pages[1].mip_levels = 1U;
    pages[1].alpha_mode = DAK_RENDER_ALPHA_PREMULTIPLIED;
    pages[1].pixel_format = DAK_RENDER_PIXEL_INDEX8;
    pages[1].resident = 0U; /* streamed after the initial catalog upload */

    pages[2].page_id = 3U;
    pages[2].texture_set_id = 3U;
    pages[2].texture_layer = 0U;
    pages[2].width = 2U;
    pages[2].height = 2U;
    pages[2].mip_levels = 1U;
    pages[2].alpha_mode = DAK_RENDER_ALPHA_PREMULTIPLIED;
    pages[2].pixel_format = DAK_RENDER_PIXEL_RGBA8;
    pages[2].resident = 1U; /* permanent fallback page */

    DakGameRenderFrame frames[3]{};
    frames[0].asset_id = 10U;
    frames[0].page_id = 1U;
    frames[0].width = 2U;
    frames[0].height = 2U;
    frames[0].pivot_x_q16 = kQ16;
    frames[0].pivot_y_q16 = kQ16;

    frames[1].asset_id = 20U;
    frames[1].page_id = 2U;
    frames[1].width = 2U;
    frames[1].height = 2U;
    frames[1].palette_id = 7U;
    frames[1].pivot_x_q16 = kQ16;
    frames[1].pivot_y_q16 = kQ16;

    frames[2].asset_id = 99U;
    frames[2].page_id = 3U;
    frames[2].width = 2U;
    frames[2].height = 2U;
    frames[2].pivot_x_q16 = kQ16;
    frames[2].pivot_y_q16 = kQ16;

    const DakGameRenderCatalog catalog{frames, 3U, pages, 3U, 99U};
    assert(dak_game_render_catalog_validate(&catalog) == DAK_GAME_OK);

    std::array<std::uint8_t, 16> rgba_pixels{
        255U, 0U, 0U, 255U, 255U, 0U, 0U, 255U,
        255U, 0U, 0U, 255U, 255U, 0U, 0U, 255U
    };
    std::array<std::uint8_t, 4> index_pixels{1U, 1U, 1U, 1U};
    std::array<std::uint8_t, 16> fallback_pixels{
        0U, 0U, 128U, 128U, 0U, 0U, 128U, 128U,
        0U, 0U, 128U, 128U, 0U, 0U, 128U, 128U
    };
    std::array<std::uint8_t, 256U * 4U> palette_pixels{};
    palette_pixels[4U] = 0U;
    palette_pixels[5U] = 128U;
    palette_pixels[6U] = 0U;
    palette_pixels[7U] = 128U;

    const MipLevelPixels rgba_mip{
        2U, 2U, std::span<const std::uint8_t>(rgba_pixels.data(), rgba_pixels.size())
    };
    const MipLevelPixels index_mip{
        2U, 2U, std::span<const std::uint8_t>(index_pixels.data(), index_pixels.size())
    };
    const MipLevelPixels fallback_mip{
        2U, 2U, std::span<const std::uint8_t>(fallback_pixels.data(), fallback_pixels.size())
    };
    const AtlasPagePixels uploads[2]{
        {1U, std::span<const MipLevelPixels>(&rgba_mip, 1U)},
        {3U, std::span<const MipLevelPixels>(&fallback_mip, 1U)}
    };
    const PalettePixels palettes[1]{
        {7U, std::span<const std::uint8_t>(palette_pixels.data(), palette_pixels.size())}
    };

    X11RendererConfig renderer_config{};
    renderer_config.title = "Potreby GLX renderer regression";
    renderer_config.width = 64U;
    renderer_config.height = 64U;
    renderer_config.max_sprites = 4U;

    PotrebyX11Renderer renderer;
    std::string error;
    if (!renderer.create(renderer_config, error)) {
        std::cerr << "X11 renderer create failed: " << error << '\n';
        return 2;
    }
    if (!renderer.uploadCatalog(catalog, uploads, palettes, error)) {
        std::cerr << "X11 renderer atlas upload failed: " << error << '\n';
        return 3;
    }

    DakGameRenderPage streamed_page = pages[1];
    streamed_page.resident = 1U;
    if (!renderer.streamPage(
        streamed_page, std::span<const MipLevelPixels>(&index_mip, 1U), error
    )) {
        std::cerr << "INDEX8 page streaming failed: " << error << '\n';
        return 4;
    }
    pages[1].resident = 1U;

    DakGameRenderConfig render_config{};
    render_config.struct_size = static_cast<std::uint32_t>(sizeof(render_config));
    render_config.abi_major = DAK_GAME_RENDER_ABI_MAJOR;
    render_config.abi_minor = DAK_GAME_RENDER_ABI_MINOR;
    render_config.allow_unknown_placeholder = 1U;

    DakGameRenderSprite sprites[2]{
        make_sprite(10U, DAK_RENDER_OPAQUE, 0, 1U),
        make_sprite(20U, DAK_RENDER_PREMULTIPLIED, 1, 2U)
    };
    sprites[1].scale_x_q16 = 20 * kQ16;
    sprites[1].scale_y_q16 = 20 * kQ16;
    sprites[1].world_x_q16 = 12 * kQ16;
    sprites[1].world_y_q16 = 12 * kQ16;
    DakGameRenderSortKey sort_keys[2]{};
    DakGameRenderSortKey sort_scratch[2]{};
    DakGameSpriteInstance instances[2]{};
    DakGameRenderBatch batches[2]{};
    DakGameRenderReport report{};

    assert(dak_game_render_build_frame(
        &catalog, &render_config, sprites, 2U,
        sort_keys, 2U, sort_scratch, 2U,
        instances, 2U, batches, 2U, &report
    ) == DAK_GAME_OK);
    assert(report.instance_count == 2U);
    assert(report.batch_count == 2U);
    assert(instances[0].resolved_asset_id == 10U);
    assert(instances[1].resolved_asset_id == 20U);

    const X11Camera camera{
        0.0F, 0.0F, 64.0F, 64.0F, {0.0F, 0.0F, 0.0F, 1.0F}
    };

    DakGameStatus game_status = DAK_GAME_OK;
    constexpr std::size_t kMeasuredFrames = 120U;
    for (std::size_t frame = 0U; frame < kMeasuredFrames; ++frame) {
        if (!renderer.pollEvents()) {
            std::cerr << "X11 window closed during the renderer regression\n";
            return 4;
        }
        if (!renderer.buildAndDrawFrame(
            catalog, render_config, sprites, 2U,
            sort_keys, 2U, sort_scratch, 2U,
            instances, 2U, batches, 2U, report,
            camera, game_status, error
        )) {
            std::cerr << "X11 game frame failed (DAK status "
                      << static_cast<int>(game_status) << "): " << error << '\n';
            return 5;
        }
    }

    std::vector<std::uint8_t> screenshot(64U * 64U * 4U);
    if (!renderer.captureRgba(screenshot, error)) {
        std::cerr << "front-buffer capture failed: " << error << '\n';
        return 6;
    }

    const std::size_t center = (32U * 64U + 32U) * 4U;
    const int red = screenshot[center];
    const int green = screenshot[center + 1U];
    const int blue = screenshot[center + 2U];
    const int alpha = screenshot[center + 3U];
    const std::size_t corner = (1U * 64U + 1U) * 4U;
    const int corner_red = screenshot[corner];
    const int corner_green = screenshot[corner + 1U];
    if (std::abs(red - 127) > 3 || std::abs(green - 128) > 3 ||
        blue > 3 || std::abs(alpha - 255) > 3) {
        std::cerr << "unexpected PMA compositing at screen center: "
                  << red << ',' << green << ',' << blue << ',' << alpha << '\n';
        return 7;
    }
    if (std::abs(corner_red - 255) > 3 || corner_green > 3) {
        std::cerr << "foreground sprite unexpectedly covered the stage corner: "
                  << corner_red << ',' << corner_green << '\n';
        return 8;
    }

    const std::string screenshot_path = argc > 1
        ? argv[1] : "potreby-x11-renderer-regression.ppm";
    if (!renderer.writePpm(screenshot_path, error)) {
        std::cerr << "PPM screenshot write failed: " << error << '\n';
        return 9;
    }

    if (!renderer.evictPage(2U, 0U, error)) {
        std::cerr << "INDEX8 page eviction failed: " << error << '\n';
        return 9;
    }
    pages[1].resident = 0U;
    assert(dak_game_render_catalog_validate(&catalog) == DAK_GAME_OK);
    if (!renderer.buildAndDrawFrame(
        catalog, render_config, sprites, 2U,
        sort_keys, 2U, sort_scratch, 2U,
        instances, 2U, batches, 2U, report,
        camera, game_status, error
    )) {
        std::cerr << "fallback frame failed after eviction (DAK status "
                  << static_cast<int>(game_status) << "): " << error << '\n';
        return 10;
    }
    assert(instances[1].resolved_asset_id == 99U);
    if (!renderer.captureRgba(screenshot, error)) {
        std::cerr << "fallback frame readback failed: " << error << '\n';
        return 11;
    }
    const int fallback_red = screenshot[center];
    const int fallback_green = screenshot[center + 1U];
    const int fallback_blue = screenshot[center + 2U];
    if (std::abs(fallback_red - 127) > 3 ||
        fallback_green > 3 || std::abs(fallback_blue - 128) > 3) {
        std::cerr << "evicted page did not resolve through the resident fallback: "
                  << fallback_red << ',' << fallback_green << ',' << fallback_blue << '\n';
        return 12;
    }

    const FramePacingStats pacing = renderer.framePacing();
    const std::string metrics_path = argc > 2
        ? argv[2] : "potreby-x11-renderer-metrics.json";
    std::ofstream metrics(metrics_path, std::ios::trunc);
    if (!metrics) {
        std::cerr << "cannot write frame-pacing JSON: " << metrics_path << '\\n';
        return 13;
    }
    metrics << std::fixed << std::setprecision(4)
            << "{\n"
            << "  \"schema\": \"potreby.x11-frame-pacing.v1\",\n"
            << "  \"frames_rendered\": " << pacing.frames_rendered << ",\n"
            << "  \"p50_frame_ms\": " << pacing.p50_frame_ms << ",\n"
            << "  \"p95_frame_ms\": " << pacing.p95_frame_ms << ",\n"
            << "  \"p99_frame_ms\": " << pacing.p99_frame_ms << ",\n"
            << "  \"width\": " << renderer.width() << ",\n"
            << "  \"height\": " << renderer.height() << ",\n"
            << "  \"center_rgba\": [" << red << ',' << green << ',' << blue << ',' << alpha << "],\n"
            << "  \"corner_rg\": [" << corner_red << ',' << corner_green << "]\n"
            << "}\n";
    if (!metrics.good()) {
        std::cerr << "frame-pacing JSON write failed: " << metrics_path << '\\n';
        return 14;
    }

    std::cout << "POTREBY_X11_GLX_RENDERER_V1:PASS"
              << " renderer=" << renderer.rendererName()
              << " frames=" << pacing.frames_rendered
              << " p50_ms=" << pacing.p50_frame_ms
              << " p95_ms=" << pacing.p95_frame_ms
              << " p99_ms=" << pacing.p99_frame_ms
              << " center_rgba=" << red << ',' << green << ',' << blue << ',' << alpha
              << " corner_rg=" << corner_red << ',' << corner_green
              << " screenshot=" << screenshot_path << '\n';
    return 0;
}
