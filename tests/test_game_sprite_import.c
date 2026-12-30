#include "dak/game/sprite_import.h"

#ifdef NDEBUG
#undef NDEBUG
#endif

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(DAK_GAME_SPRITE_IMPORT_HAS_PNG)
#include <png.h>
#endif

#if defined(DAK_GAME_SPRITE_IMPORT_HAS_WEBP)
#include <webp/encode.h>
#endif

typedef struct TestTextureProvider {
    uint32_t uploads;
    uint32_t destroys;
    uint32_t fail_on_upload;
    uint8_t uploaded_pixels[8][4];
} TestTextureProvider;

typedef struct TestImporter {
    DakGameAssetRegistry registry;
    DakGameAssetSlot asset_slots[8];
    DakGameSpriteImporter importer;
    DakGameRenderFrame frames[8];
    DakGameRenderPage pages[8];
    TestTextureProvider textures;
} TestImporter;

static DakGameSpriteImportStatus test_upload_rgba8(
    void *user_data,
    const uint8_t *premultiplied_rgba,
    uint32_t width,
    uint32_t height,
    uint32_t stride_bytes,
    uint32_t *texture_set_id_out,
    uint32_t *texture_layer_out,
    uint16_t *mip_levels_out) {
    TestTextureProvider *provider = (TestTextureProvider *)user_data;

    assert(provider != NULL);
    assert(premultiplied_rgba != NULL);
    assert(width == 1u && height == 1u);
    assert(stride_bytes == 4u);

    if (provider->fail_on_upload != 0u &&
        provider->uploads + 1u == provider->fail_on_upload) {
        ++provider->uploads;
        return DAK_GAME_SPRITE_IMPORT_TEXTURE_UPLOAD_FAILED;
    }

    ++provider->uploads;
    memcpy(provider->uploaded_pixels[provider->uploads - 1u], premultiplied_rgba, 4u);
    *texture_set_id_out = 1u;
    *texture_layer_out = provider->uploads - 1u;
    *mip_levels_out = 1u;
    return DAK_GAME_SPRITE_IMPORT_OK;
}

static void test_destroy_rgba8(
    void *user_data,
    uint32_t texture_set_id,
    uint32_t texture_layer) {
    TestTextureProvider *provider = (TestTextureProvider *)user_data;
    assert(provider != NULL);
    assert(texture_set_id == 1u);
    (void)texture_layer;
    ++provider->destroys;
}

static void importer_init(TestImporter *fixture) {
    DakGameSpriteImporterConfig config;

    memset(fixture, 0, sizeof(*fixture));
    assert(dak_game_asset_registry_init(
        &fixture->registry, fixture->asset_slots, 8u) == DAK_GAME_ASSET_OK);

    memset(&config, 0, sizeof(config));
    config.asset_registry = &fixture->registry;
    config.frames = fixture->frames;
    config.frame_capacity = 8u;
    config.pages = fixture->pages;
    config.page_capacity = 8u;
    config.first_page_id = 10u;
    config.texture_provider.user_data = &fixture->textures;
    config.texture_provider.upload_rgba8 = test_upload_rgba8;
    config.texture_provider.destroy_rgba8 = test_destroy_rgba8;

    assert(dak_game_sprite_importer_init(&fixture->importer, &config) ==
           DAK_GAME_SPRITE_IMPORT_OK);
}

static void test_tga_rgba_decoder_and_alpha(void) {
    const uint8_t tga[] = {
        0u, 0u, 2u, 0u, 0u, 0u, 0u, 0u,
        0u, 0u, 0u, 0u, 1u, 0u, 1u, 0u,
        32u, 0x28u,
        30u, 60u, 120u, 128u
    };
    DakGameSpriteDecodedImage image;

    assert(dak_game_sprite_decode_memory(tga, sizeof(tga), &image) ==
           DAK_GAME_SPRITE_IMPORT_OK);
    assert(image.width == 1u && image.height == 1u);
    assert(image.stride_bytes == 4u);
    assert(image.rgba[0] == 120u);
    assert(image.rgba[1] == 60u);
    assert(image.rgba[2] == 30u);
    assert(image.rgba[3] == 128u);
    dak_game_sprite_decoded_image_free(&image);
    assert(image.rgba == NULL);
}

static void test_tga_rle_and_bmp_decoders(void) {
    const uint8_t tga_rle[] = {
        0u, 0u, 10u, 0u, 0u, 0u, 0u, 0u,
        0u, 0u, 0u, 0u, 1u, 0u, 1u, 0u,
        32u, 0x28u,
        0x80u, 9u, 8u, 7u, 255u
    };
    const uint8_t bmp[] = {
        'B', 'M', 58u, 0u, 0u, 0u, 0u, 0u, 0u, 0u,
        54u, 0u, 0u, 0u,
        40u, 0u, 0u, 0u,
        1u, 0u, 0u, 0u, 1u, 0u, 0u, 0u,
        1u, 0u, 24u, 0u, 0u, 0u, 0u, 0u,
        4u, 0u, 0u, 0u, 0u, 0u, 0u, 0u,
        0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u,
        0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u,
        3u, 2u, 1u, 0u
    };
    DakGameSpriteDecodedImage image;

    assert(dak_game_sprite_decode_memory(
        tga_rle, sizeof(tga_rle), &image) == DAK_GAME_SPRITE_IMPORT_OK);
    assert(image.rgba[0] == 7u && image.rgba[1] == 8u);
    assert(image.rgba[2] == 9u && image.rgba[3] == 255u);
    dak_game_sprite_decoded_image_free(&image);

    assert(dak_game_sprite_decode_memory(
        bmp, sizeof(bmp), &image) == DAK_GAME_SPRITE_IMPORT_OK);
    assert(image.width == 1u && image.height == 1u);
    assert(image.rgba[0] == 1u && image.rgba[1] == 2u);
    assert(image.rgba[2] == 3u && image.rgba[3] == 255u);
    dak_game_sprite_decoded_image_free(&image);
}

#if defined(DAK_GAME_SPRITE_IMPORT_HAS_PNG)
static void test_png_codec_when_available(void) {
    const uint8_t source_pixel[] = {90u, 80u, 70u, 128u};
    png_image png;
    png_alloc_size_t encoded_size = 0u;
    uint8_t *encoded;
    DakGameSpriteDecodedImage decoded;

    memset(&png, 0, sizeof(png));
    png.version = PNG_IMAGE_VERSION;
    png.width = 1u;
    png.height = 1u;
    png.format = PNG_FORMAT_RGBA;
    assert(png_image_write_to_memory(
        &png, NULL, &encoded_size, 0, source_pixel, 4, NULL) != 0);
    assert(encoded_size > 0u);
    encoded = (uint8_t *)malloc((size_t)encoded_size);
    assert(encoded != NULL);
    assert(png_image_write_to_memory(
        &png, encoded, &encoded_size, 0, source_pixel, 4, NULL) != 0);

    assert(dak_game_sprite_decode_memory(
        encoded, (size_t)encoded_size, &decoded) == DAK_GAME_SPRITE_IMPORT_OK);
    assert(decoded.width == 1u && decoded.height == 1u);
    assert(memcmp(decoded.rgba, source_pixel, sizeof(source_pixel)) == 0);

    dak_game_sprite_decoded_image_free(&decoded);
    png_image_free(&png);
    free(encoded);
}
#endif

#if defined(DAK_GAME_SPRITE_IMPORT_HAS_WEBP)
static void test_webp_codec_when_available(void) {
    const uint8_t source_pixel[] = {140u, 100u, 60u, 128u};
    uint8_t *encoded = NULL;
    size_t encoded_size;
    DakGameSpriteDecodedImage decoded;

    encoded_size = WebPEncodeLosslessRGBA(
        source_pixel, 1, 1, 4, &encoded);
    assert(encoded_size > 0u && encoded != NULL);
    assert(dak_game_sprite_decode_memory(
        encoded, encoded_size, &decoded) == DAK_GAME_SPRITE_IMPORT_OK);
    assert(decoded.width == 1u && decoded.height == 1u);
    assert(memcmp(decoded.rgba, source_pixel, sizeof(source_pixel)) == 0);

    dak_game_sprite_decoded_image_free(&decoded);
    WebPFree(encoded);
}
#endif

static void test_decoder_rejects_truncated_and_unknown_data(void) {
    const uint8_t broken_bmp[] = {'B', 'M', 0u, 0u, 0u};
    const uint8_t unknown[] = {'N', 'O', 'T', 'A', 'N', 'I', 'M', 'G'};
    DakGameSpriteDecodedImage image;

    assert(dak_game_sprite_decode_memory(
        broken_bmp, sizeof(broken_bmp), &image) ==
        DAK_GAME_SPRITE_IMPORT_DECODE_FAILED);
    assert(dak_game_sprite_decode_memory(
        unknown, sizeof(unknown), &image) ==
        DAK_GAME_SPRITE_IMPORT_UNSUPPORTED_FORMAT);
    assert(image.rgba == NULL);
}

static void test_import_registers_sorted_assets_and_premultiplies_alpha(void) {
    TestImporter fixture;
    const uint8_t pixel_a[] = {200u, 100u, 50u, 128u};
    const uint8_t pixel_b[] = {10u, 20u, 30u, 255u};
    DakGameSpritePixelsView sources[] = {
        {200u, 1u, 1u, 1u, 4u, pixel_a},
        {100u, 1u, 1u, 1u, 4u, pixel_b}
    };
    DakGameSpriteImportResult results[2];
    DakGameRenderCatalog catalog;
    DakGameAssetInfo info;

    importer_init(&fixture);
    assert(dak_game_sprite_import_batch_rgba8(
        &fixture.importer, sources, 2u, results, 2u) ==
        DAK_GAME_SPRITE_IMPORT_OK);

    assert(results[0].asset_id == 200u);
    assert(results[1].asset_id == 100u);
    assert(fixture.importer.frame_count == 2u);
    assert(fixture.importer.frames[0].asset_id == 100u);
    assert(fixture.importer.frames[1].asset_id == 200u);
    assert(fixture.importer.fallback_asset_id == 100u);
    assert(fixture.textures.uploads == 2u);
    assert(fixture.textures.destroys == 0u);
    assert(fixture.textures.uploaded_pixels[0][0] == 100u);
    assert(fixture.textures.uploaded_pixels[0][1] == 50u);
    assert(fixture.textures.uploaded_pixels[0][2] == 25u);
    assert(fixture.textures.uploaded_pixels[0][3] == 128u);

    assert(dak_game_sprite_importer_catalog(
        &fixture.importer, &catalog) == DAK_GAME_SPRITE_IMPORT_OK);
    assert(catalog.frame_count == 2u && catalog.page_count == 2u);
    assert(dak_game_render_catalog_validate(&catalog) == DAK_GAME_OK);

    assert(dak_game_asset_inspect(
        &fixture.registry, results[0].asset_handle, &info) == DAK_GAME_ASSET_OK);
    assert(info.asset_id == 200u);
    assert(info.state == DAK_GAME_ASSET_READY);
    assert(info.content_hash == results[0].content_hash);
}

static void test_import_memory_decodes_and_registers_in_one_call(void) {
    TestImporter fixture;
    const uint8_t tga[] = {
        0u, 0u, 2u, 0u, 0u, 0u, 0u, 0u,
        0u, 0u, 0u, 0u, 1u, 0u, 1u, 0u,
        32u, 0x28u,
        30u, 60u, 120u, 255u
    };
    DakGameSpriteImportResult result;

    importer_init(&fixture);
    assert(dak_game_sprite_import_memory(
        &fixture.importer, 88u, 3u, tga, sizeof(tga), &result) ==
        DAK_GAME_SPRITE_IMPORT_OK);
    assert(result.asset_id == 88u && result.version == 3u);
    assert(result.width == 1u && result.height == 1u);
    assert(fixture.importer.frame_count == 1u);
    assert(fixture.textures.uploads == 1u);
}

static void test_import_remove_respects_live_asset_references(void) {
    TestImporter fixture;
    const uint8_t pixel[] = {11u, 22u, 33u, 255u};
    DakGameSpritePixelsView source = {77u, 1u, 1u, 1u, 4u, pixel};
    DakGameSpriteImportResult result;

    importer_init(&fixture);
    assert(dak_game_sprite_import_rgba8(
        &fixture.importer, &source, &result) == DAK_GAME_SPRITE_IMPORT_OK);
    assert(dak_game_asset_acquire(
        &fixture.registry, result.asset_handle) == DAK_GAME_ASSET_OK);

    assert(dak_game_sprite_import_remove(&fixture.importer, 77u) ==
           DAK_GAME_SPRITE_IMPORT_ASSET_IN_USE);
    assert(fixture.textures.destroys == 0u);

    assert(dak_game_asset_release_reference(
        &fixture.registry, result.asset_handle) == DAK_GAME_ASSET_OK);
    assert(dak_game_sprite_import_remove(&fixture.importer, 77u) ==
           DAK_GAME_SPRITE_IMPORT_OK);
    assert(fixture.textures.destroys == 1u);
    assert(fixture.importer.frame_count == 0u);
    assert(fixture.importer.page_count == 0u);
}

static void test_batch_failure_rolls_back_uploaded_textures_and_registry(void) {
    TestImporter fixture;
    const uint8_t pixel_a[] = {1u, 2u, 3u, 255u};
    const uint8_t pixel_b[] = {4u, 5u, 6u, 255u};
    DakGameSpritePixelsView sources[] = {
        {301u, 1u, 1u, 1u, 4u, pixel_a},
        {302u, 1u, 1u, 1u, 4u, pixel_b}
    };
    DakGameSpriteImportResult results[2];
    uint32_t index;

    importer_init(&fixture);
    fixture.textures.fail_on_upload = 2u;

    assert(dak_game_sprite_import_batch_rgba8(
        &fixture.importer, sources, 2u, results, 2u) ==
        DAK_GAME_SPRITE_IMPORT_TEXTURE_UPLOAD_FAILED);
    assert(fixture.textures.uploads == 2u);
    assert(fixture.textures.destroys == 1u);
    assert(fixture.importer.frame_count == 0u);
    assert(fixture.importer.page_count == 0u);
    assert(fixture.registry.active_count == 0u);

    for (index = 0u; index < fixture.registry.capacity; ++index) {
        assert(fixture.asset_slots[index].active == 0u);
    }
}

static void test_batch_validation_prevents_partial_mutation(void) {
    TestImporter fixture;
    const uint8_t pixel[] = {1u, 2u, 3u, 255u};
    DakGameSpritePixelsView sources[] = {
        {401u, 1u, 1u, 1u, 4u, pixel},
        {402u, 1u, 1u, 1u, 3u, pixel}
    };
    DakGameSpriteImportResult results[2];

    importer_init(&fixture);
    assert(dak_game_sprite_import_batch_rgba8(
        &fixture.importer, sources, 2u, results, 2u) ==
        DAK_GAME_SPRITE_IMPORT_INVALID_ARGUMENT);
    assert(fixture.registry.active_count == 0u);
    assert(fixture.textures.uploads == 0u);
    assert(fixture.importer.frame_count == 0u);
}

int main(void) {
    test_tga_rgba_decoder_and_alpha();
    test_tga_rle_and_bmp_decoders();
    test_decoder_rejects_truncated_and_unknown_data();
#if defined(DAK_GAME_SPRITE_IMPORT_HAS_PNG)
    test_png_codec_when_available();
#endif
#if defined(DAK_GAME_SPRITE_IMPORT_HAS_WEBP)
    test_webp_codec_when_available();
#endif
    test_import_registers_sorted_assets_and_premultiplies_alpha();
    test_import_memory_decodes_and_registers_in_one_call();
    test_import_remove_respects_live_asset_references();
    test_batch_failure_rolls_back_uploaded_textures_and_registry();
    test_batch_validation_prevents_partial_mutation();
    puts("DAK game sprite import tests passed");
    return 0;
}
