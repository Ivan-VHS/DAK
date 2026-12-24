#include "dak/game/sprite_import.h"

#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(DAK_GAME_SPRITE_IMPORT_HAS_PNG)
#include <png.h>
#endif

#if defined(DAK_GAME_SPRITE_IMPORT_HAS_WEBP)
#include <webp/decode.h>
#endif

#define DAK_GAME_SPRITE_IMPORT_MAX_PATH_BYTES 4096u
#define DAK_GAME_SPRITE_IMPORT_FNV_OFFSET UINT64_C(14695981039346656037)
#define DAK_GAME_SPRITE_IMPORT_FNV_PRIME UINT64_C(1099511628211)

typedef struct SpriteImportUpload {
    uint32_t texture_set_id;
    uint32_t texture_layer;
    uint16_t mip_levels;
    uint16_t uploaded;
    uint32_t page_id;
    uint64_t content_hash;
    size_t pixel_bytes;
    uint8_t *premultiplied_rgba;
    DakGameAssetHandle asset_handle;
    uint64_t request_sequence;
    uint32_t registered;
    uint32_t requested;
    uint32_t completed;
} SpriteImportUpload;

static uint16_t read_u16_le(const uint8_t *bytes) {
    return (uint16_t)((uint16_t)bytes[0] | ((uint16_t)bytes[1] << 8u));
}

static uint32_t read_u32_le(const uint8_t *bytes) {
    return (uint32_t)bytes[0] |
           ((uint32_t)bytes[1] << 8u) |
           ((uint32_t)bytes[2] << 16u) |
           ((uint32_t)bytes[3] << 24u);
}

static int image_shape_valid(uint32_t width, uint32_t height,
                             uint32_t *stride_out, size_t *bytes_out) {
    uint64_t pixels;
    uint64_t bytes;

    if (width == 0u || height == 0u ||
        width > DAK_GAME_SPRITE_IMPORT_MAX_DIMENSION ||
        height > DAK_GAME_SPRITE_IMPORT_MAX_DIMENSION) {
        return 0;
    }

    pixels = (uint64_t)width * (uint64_t)height;
    bytes = pixels * UINT64_C(4);
    if (pixels > DAK_GAME_SPRITE_IMPORT_MAX_PIXELS ||
        bytes > DAK_GAME_SPRITE_IMPORT_MAX_ENCODED_BYTES ||
        bytes > (uint64_t)SIZE_MAX ||
        (uint64_t)width * UINT64_C(4) > UINT32_MAX) {
        return 0;
    }

    if (stride_out != NULL) {
        *stride_out = width * 4u;
    }
    if (bytes_out != NULL) {
        *bytes_out = (size_t)bytes;
    }
    return 1;
}

static DakGameSpriteImportStatus image_allocate(
    uint32_t width,
    uint32_t height,
    DakGameSpriteDecodedImage *image_out) {
    uint32_t stride;
    size_t bytes;

    if (image_out == NULL) {
        return DAK_GAME_SPRITE_IMPORT_INVALID_ARGUMENT;
    }
    memset(image_out, 0, sizeof(*image_out));
    if (!image_shape_valid(width, height, &stride, &bytes)) {
        return DAK_GAME_SPRITE_IMPORT_RESOURCE_LIMIT;
    }

    image_out->rgba = (uint8_t *)malloc(bytes);
    if (image_out->rgba == NULL) {
        return DAK_GAME_SPRITE_IMPORT_RESOURCE_LIMIT;
    }
    image_out->width = width;
    image_out->height = height;
    image_out->stride_bytes = stride;
    return DAK_GAME_SPRITE_IMPORT_OK;
}

void dak_game_sprite_decoded_image_free(DakGameSpriteDecodedImage *image) {
    if (image == NULL) {
        return;
    }
    free(image->rgba);
    memset(image, 0, sizeof(*image));
}

static DakGameSpriteImportStatus decode_bmp(
    const uint8_t *bytes,
    size_t byte_count,
    DakGameSpriteDecodedImage *image_out) {
    uint32_t dib_size;
    uint32_t pixel_offset;
    uint32_t width;
    uint32_t height;
    uint32_t source_row_bytes;
    uint64_t source_bytes;
    int32_t signed_width;
    int32_t signed_height;
    uint16_t planes;
    uint16_t bits_per_pixel;
    uint32_t compression;
    int top_down;
    DakGameSpriteImportStatus status;
    uint32_t y;

    if (byte_count < 2u || bytes[0] != (uint8_t)'B' ||
        bytes[1] != (uint8_t)'M') {
        return DAK_GAME_SPRITE_IMPORT_UNSUPPORTED_FORMAT;
    }
    if (byte_count < 54u) {
        return DAK_GAME_SPRITE_IMPORT_DECODE_FAILED;
    }

    pixel_offset = read_u32_le(bytes + 10u);
    dib_size = read_u32_le(bytes + 14u);
    if (dib_size < 40u || (uint64_t)14u + dib_size > byte_count) {
        return DAK_GAME_SPRITE_IMPORT_DECODE_FAILED;
    }

    signed_width = (int32_t)read_u32_le(bytes + 18u);
    signed_height = (int32_t)read_u32_le(bytes + 22u);
    planes = read_u16_le(bytes + 26u);
    bits_per_pixel = read_u16_le(bytes + 28u);
    compression = read_u32_le(bytes + 30u);

    if (signed_width <= 0 || signed_height == 0 ||
        signed_height == INT32_MIN || planes != 1u ||
        bits_per_pixel != 24u || compression != 0u) {
        return DAK_GAME_SPRITE_IMPORT_UNSUPPORTED_FORMAT;
    }

    width = (uint32_t)signed_width;
    height = (uint32_t)(signed_height < 0 ? -signed_height : signed_height);
    if (!image_shape_valid(width, height, NULL, NULL)) {
        return DAK_GAME_SPRITE_IMPORT_RESOURCE_LIMIT;
    }

    source_row_bytes = (uint32_t)(((uint64_t)width * 3u + 3u) & ~UINT64_C(3));
    source_bytes = (uint64_t)source_row_bytes * height;
    if (pixel_offset < (uint64_t)14u + dib_size ||
        pixel_offset > byte_count ||
        source_bytes > (uint64_t)byte_count - pixel_offset) {
        return DAK_GAME_SPRITE_IMPORT_DECODE_FAILED;
    }

    status = image_allocate(width, height, image_out);
    if (status != DAK_GAME_SPRITE_IMPORT_OK) {
        return status;
    }
    top_down = signed_height < 0;

    for (y = 0u; y < height; ++y) {
        uint32_t output_y = top_down != 0 ? y : height - 1u - y;
        const uint8_t *source_row = bytes + pixel_offset +
                                    (size_t)y * source_row_bytes;
        uint8_t *output_row = image_out->rgba +
                              (size_t)output_y * image_out->stride_bytes;
        uint32_t x;

        for (x = 0u; x < width; ++x) {
            const uint8_t *pixel = source_row + (size_t)x * 3u;
            uint8_t *output = output_row + (size_t)x * 4u;
            output[0] = pixel[2];
            output[1] = pixel[1];
            output[2] = pixel[0];
            output[3] = 255u;
        }
    }

    return DAK_GAME_SPRITE_IMPORT_OK;
}

static void tga_store_pixel(
    DakGameSpriteDecodedImage *image,
    uint64_t file_pixel_index,
    const uint8_t *source_pixel,
    uint32_t bytes_per_pixel,
    uint8_t descriptor) {
    uint32_t file_x = (uint32_t)(file_pixel_index % image->width);
    uint32_t file_y = (uint32_t)(file_pixel_index / image->width);
    uint32_t x = (descriptor & 0x10u) != 0u
        ? image->width - 1u - file_x : file_x;
    uint32_t y = (descriptor & 0x20u) != 0u
        ? file_y : image->height - 1u - file_y;
    uint8_t *destination = image->rgba +
        (size_t)y * image->stride_bytes + (size_t)x * 4u;

    destination[0] = source_pixel[2];
    destination[1] = source_pixel[1];
    destination[2] = source_pixel[0];
    destination[3] = bytes_per_pixel == 4u ? source_pixel[3] : 255u;
}

static DakGameSpriteImportStatus decode_tga(
    const uint8_t *bytes,
    size_t byte_count,
    DakGameSpriteDecodedImage *image_out) {
    uint8_t color_map_type;
    uint8_t image_type;
    uint8_t pixel_depth;
    uint8_t descriptor;
    uint32_t width;
    uint32_t height;
    uint32_t bytes_per_pixel;
    size_t cursor;
    uint64_t pixel_index = 0u;
    uint64_t pixel_count;
    DakGameSpriteImportStatus status;

    if (byte_count < 18u) {
        return DAK_GAME_SPRITE_IMPORT_UNSUPPORTED_FORMAT;
    }

    color_map_type = bytes[1];
    image_type = bytes[2];
    width = read_u16_le(bytes + 12u);
    height = read_u16_le(bytes + 14u);
    pixel_depth = bytes[16];
    descriptor = bytes[17];

    if (color_map_type != 0u ||
        (image_type != 2u && image_type != 10u) ||
        (pixel_depth != 24u && pixel_depth != 32u) ||
        (descriptor & 0xc0u) != 0u) {
        return DAK_GAME_SPRITE_IMPORT_UNSUPPORTED_FORMAT;
    }
    if (!image_shape_valid(width, height, NULL, NULL)) {
        return DAK_GAME_SPRITE_IMPORT_RESOURCE_LIMIT;
    }

    bytes_per_pixel = pixel_depth / 8u;
    pixel_count = (uint64_t)width * height;
    cursor = 18u + bytes[0];
    if (cursor > byte_count) {
        return DAK_GAME_SPRITE_IMPORT_DECODE_FAILED;
    }

    status = image_allocate(width, height, image_out);
    if (status != DAK_GAME_SPRITE_IMPORT_OK) {
        return status;
    }

    if (image_type == 2u) {
        uint64_t required = pixel_count * bytes_per_pixel;
        if (required > (uint64_t)byte_count - cursor) {
            dak_game_sprite_decoded_image_free(image_out);
            return DAK_GAME_SPRITE_IMPORT_DECODE_FAILED;
        }

        while (pixel_index < pixel_count) {
            const uint8_t *pixel = bytes + cursor +
                (size_t)pixel_index * bytes_per_pixel;
            tga_store_pixel(image_out, pixel_index, pixel,
                            bytes_per_pixel, descriptor);
            ++pixel_index;
        }
        return DAK_GAME_SPRITE_IMPORT_OK;
    }

    while (pixel_index < pixel_count) {
        uint8_t packet;
        uint32_t run_length;
        uint32_t item;

        if (cursor >= byte_count) {
            dak_game_sprite_decoded_image_free(image_out);
            return DAK_GAME_SPRITE_IMPORT_DECODE_FAILED;
        }
        packet = bytes[cursor++];
        run_length = (uint32_t)(packet & 0x7fu) + 1u;
        if ((uint64_t)run_length > pixel_count - pixel_index) {
            dak_game_sprite_decoded_image_free(image_out);
            return DAK_GAME_SPRITE_IMPORT_DECODE_FAILED;
        }

        if ((packet & 0x80u) != 0u) {
            const uint8_t *pixel;
            if ((uint64_t)bytes_per_pixel > (uint64_t)byte_count - cursor) {
                dak_game_sprite_decoded_image_free(image_out);
                return DAK_GAME_SPRITE_IMPORT_DECODE_FAILED;
            }
            pixel = bytes + cursor;
            cursor += bytes_per_pixel;
            for (item = 0u; item < run_length; ++item) {
                tga_store_pixel(image_out, pixel_index++, pixel,
                                bytes_per_pixel, descriptor);
            }
        } else {
            uint64_t raw_bytes = (uint64_t)run_length * bytes_per_pixel;
            if (raw_bytes > (uint64_t)byte_count - cursor) {
                dak_game_sprite_decoded_image_free(image_out);
                return DAK_GAME_SPRITE_IMPORT_DECODE_FAILED;
            }
            for (item = 0u; item < run_length; ++item) {
                const uint8_t *pixel = bytes + cursor;
                tga_store_pixel(image_out, pixel_index++, pixel,
                                bytes_per_pixel, descriptor);
                cursor += bytes_per_pixel;
            }
        }
    }

    return DAK_GAME_SPRITE_IMPORT_OK;
}

#if defined(DAK_GAME_SPRITE_IMPORT_HAS_PNG)
static DakGameSpriteImportStatus decode_png(
    const uint8_t *bytes,
    size_t byte_count,
    DakGameSpriteDecodedImage *image_out) {
    png_image png;
    png_alloc_size_t output_bytes;
    DakGameSpriteImportStatus status;

    memset(&png, 0, sizeof(png));
    png.version = PNG_IMAGE_VERSION;
    if (png_image_begin_read_from_memory(&png, bytes, byte_count) == 0) {
        return DAK_GAME_SPRITE_IMPORT_DECODE_FAILED;
    }
    if (!image_shape_valid(png.width, png.height, NULL, NULL)) {
        png_image_free(&png);
        return DAK_GAME_SPRITE_IMPORT_RESOURCE_LIMIT;
    }

    png.format = PNG_FORMAT_RGBA;
    output_bytes = PNG_IMAGE_SIZE(png);
    if ((uint64_t)output_bytes >
        DAK_GAME_SPRITE_IMPORT_MAX_ENCODED_BYTES) {
        png_image_free(&png);
        return DAK_GAME_SPRITE_IMPORT_RESOURCE_LIMIT;
    }

    status = image_allocate(png.width, png.height, image_out);
    if (status != DAK_GAME_SPRITE_IMPORT_OK) {
        png_image_free(&png);
        return status;
    }
    if (png_image_finish_read(&png, NULL, image_out->rgba,
                              (png_int_32)image_out->stride_bytes, NULL) == 0) {
        png_image_free(&png);
        dak_game_sprite_decoded_image_free(image_out);
        return DAK_GAME_SPRITE_IMPORT_DECODE_FAILED;
    }

    png_image_free(&png);
    return DAK_GAME_SPRITE_IMPORT_OK;
}
#endif

#if defined(DAK_GAME_SPRITE_IMPORT_HAS_WEBP)
static DakGameSpriteImportStatus decode_webp(
    const uint8_t *bytes,
    size_t byte_count,
    DakGameSpriteDecodedImage *image_out) {
    int width = 0;
    int height = 0;
    size_t output_bytes;
    DakGameSpriteImportStatus status;

    if (WebPGetInfo(bytes, byte_count, &width, &height) == 0 ||
        width <= 0 || height <= 0) {
        return DAK_GAME_SPRITE_IMPORT_DECODE_FAILED;
    }
    if (!image_shape_valid((uint32_t)width, (uint32_t)height,
                           NULL, &output_bytes)) {
        return DAK_GAME_SPRITE_IMPORT_RESOURCE_LIMIT;
    }

    status = image_allocate((uint32_t)width, (uint32_t)height, image_out);
    if (status != DAK_GAME_SPRITE_IMPORT_OK) {
        return status;
    }
    if (WebPDecodeRGBAInto(bytes, byte_count, image_out->rgba,
                           output_bytes, (int)image_out->stride_bytes) == NULL) {
        dak_game_sprite_decoded_image_free(image_out);
        return DAK_GAME_SPRITE_IMPORT_DECODE_FAILED;
    }
    return DAK_GAME_SPRITE_IMPORT_OK;
}
#endif

DakGameSpriteImportStatus dak_game_sprite_decode_memory(
    const uint8_t *encoded_bytes,
    size_t encoded_size,
    DakGameSpriteDecodedImage *image_out) {
    if (image_out == NULL) {
        return DAK_GAME_SPRITE_IMPORT_INVALID_ARGUMENT;
    }
    memset(image_out, 0, sizeof(*image_out));
    if (encoded_bytes == NULL || encoded_size == 0u) {
        return DAK_GAME_SPRITE_IMPORT_INVALID_ARGUMENT;
    }
    if ((uint64_t)encoded_size > DAK_GAME_SPRITE_IMPORT_MAX_ENCODED_BYTES) {
        return DAK_GAME_SPRITE_IMPORT_RESOURCE_LIMIT;
    }

    if (encoded_size >= 8u &&
        memcmp(encoded_bytes, "\x89PNG\r\n\x1a\n", 8u) == 0) {
#if defined(DAK_GAME_SPRITE_IMPORT_HAS_PNG)
        return decode_png(encoded_bytes, encoded_size, image_out);
#else
        return DAK_GAME_SPRITE_IMPORT_UNSUPPORTED_FORMAT;
#endif
    }

    if (encoded_size >= 12u &&
        memcmp(encoded_bytes, "RIFF", 4u) == 0 &&
        memcmp(encoded_bytes + 8u, "WEBP", 4u) == 0) {
#if defined(DAK_GAME_SPRITE_IMPORT_HAS_WEBP)
        return decode_webp(encoded_bytes, encoded_size, image_out);
#else
        return DAK_GAME_SPRITE_IMPORT_UNSUPPORTED_FORMAT;
#endif
    }

    if (encoded_size >= 2u && encoded_bytes[0] == (uint8_t)'B' &&
        encoded_bytes[1] == (uint8_t)'M') {
        return decode_bmp(encoded_bytes, encoded_size, image_out);
    }

    return decode_tga(encoded_bytes, encoded_size, image_out);
}

static int registry_is_valid(const DakGameAssetRegistry *registry) {
    return registry != NULL && registry->initialized == 1u &&
           registry->slots != NULL && registry->capacity != 0u;
}

static int importer_is_valid(const DakGameSpriteImporter *importer) {
    return importer != NULL && importer->initialized == 1u &&
           registry_is_valid(importer->asset_registry) &&
           importer->frames != NULL && importer->pages != NULL &&
           importer->frame_count <= importer->frame_capacity &&
           importer->page_count <= importer->page_capacity &&
           importer->frame_capacity <= DAK_GAME_SPRITE_IMPORT_MAX_CATALOG_ENTRIES &&
           importer->page_capacity <= DAK_GAME_SPRITE_IMPORT_MAX_CATALOG_ENTRIES &&
           importer->texture_provider.upload_rgba8 != NULL &&
           importer->texture_provider.destroy_rgba8 != NULL;
}

DakGameSpriteImportStatus dak_game_sprite_importer_init(
    DakGameSpriteImporter *importer,
    const DakGameSpriteImporterConfig *config) {
    if (importer == NULL || config == NULL ||
        !registry_is_valid(config->asset_registry) ||
        config->frames == NULL || config->frame_capacity == 0u ||
        config->frame_capacity > DAK_GAME_SPRITE_IMPORT_MAX_CATALOG_ENTRIES ||
        config->pages == NULL || config->page_capacity == 0u ||
        config->page_capacity > DAK_GAME_SPRITE_IMPORT_MAX_CATALOG_ENTRIES ||
        config->first_page_id == 0u ||
        config->texture_provider.upload_rgba8 == NULL ||
        config->texture_provider.destroy_rgba8 == NULL) {
        return DAK_GAME_SPRITE_IMPORT_INVALID_ARGUMENT;
    }

    memset(importer, 0, sizeof(*importer));
    importer->asset_registry = config->asset_registry;
    importer->frames = config->frames;
    importer->frame_capacity = config->frame_capacity;
    importer->pages = config->pages;
    importer->page_capacity = config->page_capacity;
    importer->next_page_id = config->first_page_id;
    importer->fallback_asset_id = config->fallback_asset_id;
    importer->texture_provider = config->texture_provider;
    importer->initialized = 1u;
    return DAK_GAME_SPRITE_IMPORT_OK;
}

static uint64_t hash_pixels(const uint8_t *pixels, uint32_t width,
                            uint32_t height, uint32_t stride_bytes) {
    uint64_t hash = DAK_GAME_SPRITE_IMPORT_FNV_OFFSET;
    uint32_t y;

    for (y = 0u; y < height; ++y) {
        const uint8_t *row = pixels + (size_t)y * stride_bytes;
        size_t row_bytes = (size_t)width * 4u;
        size_t index;
        for (index = 0u; index < row_bytes; ++index) {
            hash ^= row[index];
            hash *= DAK_GAME_SPRITE_IMPORT_FNV_PRIME;
        }
    }
    return hash == 0u ? 1u : hash;
}

static void premultiply_rgba(uint8_t *pixels, uint32_t width,
                             uint32_t height, uint32_t stride_bytes) {
    uint32_t y;
    for (y = 0u; y < height; ++y) {
        uint8_t *row = pixels + (size_t)y * stride_bytes;
        uint32_t x;
        for (x = 0u; x < width; ++x) {
            uint8_t *pixel = row + (size_t)x * 4u;
            uint32_t alpha = pixel[3];
            pixel[0] = (uint8_t)(((uint32_t)pixel[0] * alpha + 127u) / 255u);
            pixel[1] = (uint8_t)(((uint32_t)pixel[1] * alpha + 127u) / 255u);
            pixel[2] = (uint8_t)(((uint32_t)pixel[2] * alpha + 127u) / 255u);
        }
    }
}

static int registry_contains_asset(const DakGameAssetRegistry *registry,
                                   uint64_t asset_id) {
    uint32_t index;
    for (index = 0u; index < registry->capacity; ++index) {
        const DakGameAssetSlot *slot = &registry->slots[index];
        if (slot->active == 1u && slot->asset_id == asset_id) {
            return 1;
        }
    }
    return 0;
}

static size_t registry_available_slots(const DakGameAssetRegistry *registry) {
    size_t available = 0u;
    uint32_t index;
    for (index = 0u; index < registry->capacity; ++index) {
        const DakGameAssetSlot *slot = &registry->slots[index];
        if (slot->active == 0u && slot->retired == 0u) {
            ++available;
        }
    }
    return available;
}

static int texture_page_compatible(
    const DakGameRenderPage *pages,
    size_t page_count,
    const DakGameRenderPage *candidate) {
    size_t index;
    for (index = 0u; index < page_count; ++index) {
        const DakGameRenderPage *page = &pages[index];
        if (page->texture_set_id != candidate->texture_set_id) {
            continue;
        }
        if (page->width != candidate->width ||
            page->height != candidate->height ||
            page->mip_levels != candidate->mip_levels ||
            page->alpha_mode != candidate->alpha_mode ||
            page->pixel_format != candidate->pixel_format ||
            page->texture_layer == candidate->texture_layer) {
            return 0;
        }
    }
    return 1;
}

static void rollback_uploads(
    DakGameSpriteImporter *importer,
    SpriteImportUpload *uploads,
    size_t count) {
    size_t index;
    for (index = count; index > 0u; --index) {
        SpriteImportUpload *upload = &uploads[index - 1u];
        if (upload->uploaded != 0u) {
            importer->texture_provider.destroy_rgba8(
                importer->texture_provider.user_data,
                upload->texture_set_id,
                upload->texture_layer);
            upload->uploaded = 0u;
        }
    }
}

static int rollback_registry(
    DakGameSpriteImporter *importer,
    SpriteImportUpload *uploads,
    size_t count) {
    size_t index;
    int complete = 1;

    for (index = count; index > 0u; --index) {
        SpriteImportUpload *upload = &uploads[index - 1u];
        if (upload->registered == 0u) {
            continue;
        }

        if (upload->requested != 0u && upload->completed == 0u &&
            dak_game_asset_fail(
                importer->asset_registry,
                upload->asset_handle,
                upload->request_sequence) != DAK_GAME_ASSET_OK) {
            complete = 0;
        }

        if (dak_game_asset_unregister(
                importer->asset_registry, upload->asset_handle) ==
            DAK_GAME_ASSET_OK) {
            upload->registered = 0u;
        } else {
            complete = 0;
        }
    }

    return complete;
}

static void free_uploads(SpriteImportUpload *uploads, size_t count) {
    size_t index;
    if (uploads == NULL) {
        return;
    }
    for (index = 0u; index < count; ++index) {
        free(uploads[index].premultiplied_rgba);
    }
    free(uploads);
}

static size_t frame_insert_index(
    const DakGameSpriteImporter *importer,
    uint64_t asset_id) {
    size_t low = 0u;
    size_t high = importer->frame_count;
    while (low < high) {
        size_t middle = low + (high - low) / 2u;
        if (importer->frames[middle].asset_id < asset_id) {
            low = middle + 1u;
        } else {
            high = middle;
        }
    }
    return low;
}

static void remove_frame_at(DakGameSpriteImporter *importer, size_t index) {
    if (index + 1u < importer->frame_count) {
        memmove(&importer->frames[index], &importer->frames[index + 1u],
                (importer->frame_count - index - 1u) *
                    sizeof(importer->frames[0]));
    }
    --importer->frame_count;
}

static void remove_page_at(DakGameSpriteImporter *importer, size_t index) {
    if (index + 1u < importer->page_count) {
        memmove(&importer->pages[index], &importer->pages[index + 1u],
                (importer->page_count - index - 1u) *
                    sizeof(importer->pages[0]));
    }
    --importer->page_count;
}

DakGameSpriteImportStatus dak_game_sprite_import_batch_rgba8(
    DakGameSpriteImporter *importer,
    const DakGameSpritePixelsView *sources,
    size_t source_count,
    DakGameSpriteImportResult *results_out,
    size_t result_capacity) {
    SpriteImportUpload *uploads = NULL;
    DakGameRenderFrame *candidate_frames = NULL;
    DakGameRenderPage *candidate_pages = NULL;
    size_t total_pixel_bytes = 0u;
    size_t registered_count = 0u;
    size_t uploaded_count = 0u;
    size_t completed_count = 0u;
    uint64_t fallback_asset_id;
    uint32_t page_id_base;
    size_t index;
    DakGameSpriteImportStatus result = DAK_GAME_SPRITE_IMPORT_OK;
    DakGameRenderCatalog candidate_catalog;
    DakGameStatus catalog_status;

    if (!importer_is_valid(importer) || sources == NULL ||
        results_out == NULL || source_count == 0u ||
        source_count > DAK_GAME_SPRITE_IMPORT_MAX_BATCH ||
        result_capacity < source_count) {
        return DAK_GAME_SPRITE_IMPORT_INVALID_ARGUMENT;
    }

    memset(results_out, 0, source_count * sizeof(*results_out));

    if (source_count > importer->frame_capacity - importer->frame_count ||
        source_count > importer->page_capacity - importer->page_count ||
        source_count > (size_t)(UINT32_MAX - importer->next_page_id)) {
        return DAK_GAME_SPRITE_IMPORT_CAPACITY;
    }
    if (source_count > registry_available_slots(importer->asset_registry) ||
        (uint64_t)source_count >
            UINT64_MAX - importer->asset_registry->next_request_sequence) {
        return DAK_GAME_SPRITE_IMPORT_CAPACITY;
    }

    for (index = 0u; index < source_count; ++index) {
        uint32_t minimum_stride;
        size_t bytes;
        size_t previous;

        if (sources[index].asset_id == 0u || sources[index].version == 0u ||
            sources[index].rgba == NULL ||
            !image_shape_valid(sources[index].width, sources[index].height,
                               &minimum_stride, NULL) ||
            sources[index].stride_bytes < minimum_stride) {
            return DAK_GAME_SPRITE_IMPORT_INVALID_ARGUMENT;
        }

        if ((uint64_t)sources[index].stride_bytes * sources[index].height >
            (uint64_t)SIZE_MAX) {
            return DAK_GAME_SPRITE_IMPORT_RESOURCE_LIMIT;
        }
        bytes = (size_t)sources[index].width * sources[index].height * 4u;
        if (bytes > DAK_GAME_SPRITE_IMPORT_MAX_BATCH_BYTES -
                        total_pixel_bytes) {
            return DAK_GAME_SPRITE_IMPORT_RESOURCE_LIMIT;
        }
        total_pixel_bytes += bytes;

        if (registry_contains_asset(importer->asset_registry,
                                   sources[index].asset_id)) {
            return DAK_GAME_SPRITE_IMPORT_INVALID_ARGUMENT;
        }
        for (previous = 0u; previous < index; ++previous) {
            if (sources[previous].asset_id == sources[index].asset_id) {
                return DAK_GAME_SPRITE_IMPORT_INVALID_ARGUMENT;
            }
        }
    }

    uploads = (SpriteImportUpload *)calloc(source_count, sizeof(*uploads));
    candidate_frames = (DakGameRenderFrame *)malloc(
        (importer->frame_count + source_count) * sizeof(*candidate_frames));
    candidate_pages = (DakGameRenderPage *)malloc(
        (importer->page_count + source_count) * sizeof(*candidate_pages));
    if (uploads == NULL || candidate_frames == NULL || candidate_pages == NULL) {
        result = DAK_GAME_SPRITE_IMPORT_RESOURCE_LIMIT;
        goto cleanup;
    }

    memcpy(candidate_frames, importer->frames,
           importer->frame_count * sizeof(*candidate_frames));
    memcpy(candidate_pages, importer->pages,
           importer->page_count * sizeof(*candidate_pages));
    fallback_asset_id = importer->fallback_asset_id;
    page_id_base = importer->next_page_id;

    for (index = 0u; index < source_count; ++index) {
        const DakGameSpritePixelsView *source = &sources[index];
        SpriteImportUpload *upload = &uploads[index];
        size_t bytes = (size_t)source->width * source->height * 4u;
        uint32_t y;

        upload->pixel_bytes = bytes;
        upload->premultiplied_rgba = (uint8_t *)malloc(bytes);
        if (upload->premultiplied_rgba == NULL) {
            result = DAK_GAME_SPRITE_IMPORT_RESOURCE_LIMIT;
            goto rollback;
        }
        for (y = 0u; y < source->height; ++y) {
            memcpy(upload->premultiplied_rgba +
                       (size_t)y * source->width * 4u,
                   source->rgba + (size_t)y * source->stride_bytes,
                   (size_t)source->width * 4u);
        }
        premultiply_rgba(upload->premultiplied_rgba,
                         source->width, source->height, source->width * 4u);
        upload->content_hash = hash_pixels(
            upload->premultiplied_rgba, source->width, source->height,
            source->width * 4u);

        {
            DakGameAssetDescriptor descriptor;
            memset(&descriptor, 0, sizeof(descriptor));
            descriptor.asset_id = source->asset_id;
            descriptor.requested_version = source->version;
            descriptor.kind = DAK_GAME_ASSET_KIND_SPRITE;
            if (dak_game_asset_register(importer->asset_registry,
                    &descriptor, &upload->asset_handle) != DAK_GAME_ASSET_OK) {
                result = DAK_GAME_SPRITE_IMPORT_ASSET_REGISTRY_FAILED;
                goto rollback;
            }
            upload->registered = 1u;
            ++registered_count;
        }

        if (dak_game_asset_request(importer->asset_registry,
                upload->asset_handle, &upload->request_sequence) !=
            DAK_GAME_ASSET_OK) {
            result = DAK_GAME_SPRITE_IMPORT_ASSET_REGISTRY_FAILED;
            goto rollback;
        }
        upload->requested = 1u;
    }

    for (index = 0u; index < source_count; ++index) {
        const DakGameSpritePixelsView *source = &sources[index];
        SpriteImportUpload *upload = &uploads[index];
        DakGameSpriteImportStatus upload_status =
            importer->texture_provider.upload_rgba8(
                importer->texture_provider.user_data,
                upload->premultiplied_rgba,
                source->width,
                source->height,
                source->width * 4u,
                &upload->texture_set_id,
                &upload->texture_layer,
                &upload->mip_levels);

        if (upload_status != DAK_GAME_SPRITE_IMPORT_OK ||
            upload->texture_set_id == 0u || upload->mip_levels == 0u) {
            result = DAK_GAME_SPRITE_IMPORT_TEXTURE_UPLOAD_FAILED;
            goto rollback;
        }
        upload->uploaded = 1u;
        ++uploaded_count;

        {
            DakGameRenderPage candidate_page;
            memset(&candidate_page, 0, sizeof(candidate_page));
            candidate_page.page_id = page_id_base + (uint32_t)index;
            candidate_page.texture_set_id = upload->texture_set_id;
            candidate_page.texture_layer = upload->texture_layer;
            candidate_page.width = source->width;
            candidate_page.height = source->height;
            candidate_page.mip_levels = upload->mip_levels;
            candidate_page.alpha_mode = DAK_RENDER_ALPHA_PREMULTIPLIED;
            candidate_page.pixel_format = DAK_RENDER_PIXEL_RGBA8;
            candidate_page.resident = 1u;

            if (!texture_page_compatible(
                    candidate_pages, importer->page_count,
                    &candidate_page)) {
                result = DAK_GAME_SPRITE_IMPORT_TEXTURE_UPLOAD_FAILED;
                goto rollback;
            }
            {
                size_t prior;
                for (prior = 0u; prior < index; ++prior) {
                    DakGameRenderPage prior_page;
                    memset(&prior_page, 0, sizeof(prior_page));
                    prior_page.texture_set_id = uploads[prior].texture_set_id;
                    prior_page.texture_layer = uploads[prior].texture_layer;
                    prior_page.width = sources[prior].width;
                    prior_page.height = sources[prior].height;
                    prior_page.mip_levels = uploads[prior].mip_levels;
                    prior_page.alpha_mode = DAK_RENDER_ALPHA_PREMULTIPLIED;
                    prior_page.pixel_format = DAK_RENDER_PIXEL_RGBA8;
                    if (uploads[prior].uploaded != 0u &&
                        !texture_page_compatible(&prior_page, 1u,
                                                 &candidate_page)) {
                        result = DAK_GAME_SPRITE_IMPORT_TEXTURE_UPLOAD_FAILED;
                        goto rollback;
                    }
                }
            }
            candidate_pages[importer->page_count + index] = candidate_page;
        }
    }

    for (index = 0u; index < source_count; ++index) {
        const DakGameSpritePixelsView *source = &sources[index];
        SpriteImportUpload *upload = &uploads[index];
        size_t insert_at;
        DakGameRenderFrame frame;

        if (dak_game_asset_complete(
                importer->asset_registry,
                upload->asset_handle,
                upload->request_sequence,
                (uint64_t)upload->pixel_bytes,
                upload->content_hash) != DAK_GAME_ASSET_OK) {
            result = DAK_GAME_SPRITE_IMPORT_ASSET_REGISTRY_FAILED;
            goto rollback;
        }
        upload->completed = 1u;
        ++completed_count;

        memset(&frame, 0, sizeof(frame));
        frame.asset_id = source->asset_id;
        frame.page_id = page_id_base + (uint32_t)index;
        frame.width = source->width;
        frame.height = source->height;
        frame.pivot_x_q16 = (int32_t)(source->width * UINT32_C(32768));
        frame.pivot_y_q16 = (int32_t)(source->height * UINT32_C(32768));

        insert_at = importer->frame_count + index;
        while (insert_at > 0u &&
               candidate_frames[insert_at - 1u].asset_id > frame.asset_id) {
            candidate_frames[insert_at] = candidate_frames[insert_at - 1u];
            --insert_at;
        }
        candidate_frames[insert_at] = frame;

        memset(&results_out[index], 0, sizeof(results_out[index]));
        results_out[index].asset_handle = upload->asset_handle;
        results_out[index].asset_id = source->asset_id;
        results_out[index].version = source->version;
        results_out[index].content_hash = upload->content_hash;
        results_out[index].page_id = frame.page_id;
        results_out[index].texture_set_id = upload->texture_set_id;
        results_out[index].texture_layer = upload->texture_layer;
        results_out[index].width = source->width;
        results_out[index].height = source->height;
        results_out[index].mip_levels = upload->mip_levels;
    }

    if (fallback_asset_id == 0u) {
        fallback_asset_id = candidate_frames[0].asset_id;
    }
    memset(&candidate_catalog, 0, sizeof(candidate_catalog));
    candidate_catalog.frames = candidate_frames;
    candidate_catalog.frame_count = importer->frame_count + source_count;
    candidate_catalog.pages = candidate_pages;
    candidate_catalog.page_count = importer->page_count + source_count;
    candidate_catalog.fallback_asset_id = fallback_asset_id;

    catalog_status = dak_game_render_catalog_validate(&candidate_catalog);
    if (catalog_status != DAK_GAME_OK) {
        result = DAK_GAME_SPRITE_IMPORT_CATALOG_INVALID;
        goto rollback;
    }

    memcpy(importer->frames, candidate_frames,
           candidate_catalog.frame_count * sizeof(*importer->frames));
    memcpy(importer->pages, candidate_pages,
           candidate_catalog.page_count * sizeof(*importer->pages));
    importer->frame_count = candidate_catalog.frame_count;
    importer->page_count = candidate_catalog.page_count;
    importer->fallback_asset_id = fallback_asset_id;
    importer->next_page_id = page_id_base + (uint32_t)source_count;
    goto cleanup;

rollback:
    (void)registered_count;
    (void)completed_count;
    rollback_uploads(importer, uploads, uploaded_count);
    if (rollback_registry(importer, uploads, source_count) == 0) {
        result = DAK_GAME_SPRITE_IMPORT_ROLLBACK_FAILED;
    }
    memset(results_out, 0, source_count * sizeof(*results_out));

cleanup:
    free(candidate_frames);
    free(candidate_pages);
    free_uploads(uploads, source_count);
    return result;
}

DakGameSpriteImportStatus dak_game_sprite_import_rgba8(
    DakGameSpriteImporter *importer,
    const DakGameSpritePixelsView *source,
    DakGameSpriteImportResult *result_out) {
    if (source == NULL || result_out == NULL) {
        return DAK_GAME_SPRITE_IMPORT_INVALID_ARGUMENT;
    }
    return dak_game_sprite_import_batch_rgba8(
        importer, source, 1u, result_out, 1u);
}

DakGameSpriteImportStatus dak_game_sprite_import_memory(
    DakGameSpriteImporter *importer,
    uint64_t asset_id,
    uint64_t version,
    const uint8_t *encoded_bytes,
    size_t encoded_size,
    DakGameSpriteImportResult *result_out) {
    DakGameSpriteDecodedImage decoded;
    DakGameSpritePixelsView source;
    DakGameSpriteImportStatus status;

    if (asset_id == 0u || version == 0u || result_out == NULL) {
        return DAK_GAME_SPRITE_IMPORT_INVALID_ARGUMENT;
    }
    status = dak_game_sprite_decode_memory(
        encoded_bytes, encoded_size, &decoded);
    if (status != DAK_GAME_SPRITE_IMPORT_OK) {
        return status;
    }

    memset(&source, 0, sizeof(source));
    source.asset_id = asset_id;
    source.version = version;
    source.width = decoded.width;
    source.height = decoded.height;
    source.stride_bytes = decoded.stride_bytes;
    source.rgba = decoded.rgba;
    status = dak_game_sprite_import_rgba8(importer, &source, result_out);
    dak_game_sprite_decoded_image_free(&decoded);
    return status;
}

DakGameSpriteImportStatus dak_game_sprite_import_file(
    DakGameSpriteImporter *importer,
    uint64_t asset_id,
    uint64_t version,
    const char *path,
    DakGameSpriteImportResult *result_out) {
    FILE *file;
    long file_length;
    uint8_t *bytes;
    size_t read_count;
    DakGameSpriteImportStatus status;

    if (path == NULL || path[0] == '\0' || result_out == NULL ||
        strlen(path) > DAK_GAME_SPRITE_IMPORT_MAX_PATH_BYTES) {
        return DAK_GAME_SPRITE_IMPORT_INVALID_ARGUMENT;
    }
    file = fopen(path, "rb");
    if (file == NULL) {
        return DAK_GAME_SPRITE_IMPORT_IO_FAILED;
    }
    if (fseek(file, 0L, SEEK_END) != 0) {
        fclose(file);
        return DAK_GAME_SPRITE_IMPORT_IO_FAILED;
    }
    file_length = ftell(file);
    if (file_length <= 0L ||
        (uint64_t)file_length > DAK_GAME_SPRITE_IMPORT_MAX_ENCODED_BYTES ||
        fseek(file, 0L, SEEK_SET) != 0) {
        fclose(file);
        return DAK_GAME_SPRITE_IMPORT_RESOURCE_LIMIT;
    }

    bytes = (uint8_t *)malloc((size_t)file_length);
    if (bytes == NULL) {
        fclose(file);
        return DAK_GAME_SPRITE_IMPORT_RESOURCE_LIMIT;
    }
    read_count = fread(bytes, 1u, (size_t)file_length, file);
    if (read_count != (size_t)file_length || ferror(file) != 0) {
        free(bytes);
        fclose(file);
        return DAK_GAME_SPRITE_IMPORT_IO_FAILED;
    }
    if (fclose(file) != 0) {
        free(bytes);
        return DAK_GAME_SPRITE_IMPORT_IO_FAILED;
    }

    status = dak_game_sprite_import_memory(
        importer, asset_id, version, bytes, read_count, result_out);
    free(bytes);
    return status;
}

DakGameSpriteImportStatus dak_game_sprite_import_remove(
    DakGameSpriteImporter *importer,
    uint64_t asset_id) {
    DakGameAssetInfo info;
    DakGameAssetHandle handle;
    size_t frame_index;
    size_t page_index;
    uint32_t page_id;
    uint32_t texture_set_id;
    uint32_t texture_layer;

    if (!importer_is_valid(importer) || asset_id == 0u) {
        return DAK_GAME_SPRITE_IMPORT_INVALID_ARGUMENT;
    }

    frame_index = frame_insert_index(importer, asset_id);
    if (frame_index >= importer->frame_count ||
        importer->frames[frame_index].asset_id != asset_id) {
        return DAK_GAME_SPRITE_IMPORT_ASSET_NOT_FOUND;
    }
    page_id = importer->frames[frame_index].page_id;
    for (page_index = 0u; page_index < importer->page_count; ++page_index) {
        if (importer->pages[page_index].page_id == page_id) {
            break;
        }
    }
    if (page_index == importer->page_count) {
        return DAK_GAME_SPRITE_IMPORT_CATALOG_INVALID;
    }

    {
        uint32_t index;
        int found = 0;
        for (index = 0u; index < importer->asset_registry->capacity; ++index) {
            const DakGameAssetSlot *slot = &importer->asset_registry->slots[index];
            if (slot->active == 1u && slot->asset_id == asset_id) {
                handle.index = index;
                handle.generation = slot->generation;
                found = 1;
                break;
            }
        }
        if (found == 0) {
            return DAK_GAME_SPRITE_IMPORT_ASSET_NOT_FOUND;
        }
    }

    if (dak_game_asset_inspect(importer->asset_registry, handle, &info) !=
        DAK_GAME_ASSET_OK) {
        return DAK_GAME_SPRITE_IMPORT_ASSET_REGISTRY_FAILED;
    }
    if (info.reference_count != 0u ||
        info.state != DAK_GAME_ASSET_READY ||
        info.reload_state != DAK_GAME_ASSET_RELOAD_NONE) {
        return DAK_GAME_SPRITE_IMPORT_ASSET_IN_USE;
    }

    texture_set_id = importer->pages[page_index].texture_set_id;
    texture_layer = importer->pages[page_index].texture_layer;
    if (dak_game_asset_unregister(importer->asset_registry, handle) !=
        DAK_GAME_ASSET_OK) {
        return DAK_GAME_SPRITE_IMPORT_ASSET_REGISTRY_FAILED;
    }

    importer->texture_provider.destroy_rgba8(
        importer->texture_provider.user_data,
        texture_set_id, texture_layer);
    remove_frame_at(importer, frame_index);
    remove_page_at(importer, page_index);
    if (importer->fallback_asset_id == asset_id) {
        importer->fallback_asset_id = importer->frame_count > 0u
            ? importer->frames[0].asset_id : 0u;
    }
    return DAK_GAME_SPRITE_IMPORT_OK;
}

DakGameSpriteImportStatus dak_game_sprite_importer_catalog(
    const DakGameSpriteImporter *importer,
    DakGameRenderCatalog *catalog_out) {
    DakGameStatus status;

    if (!importer_is_valid(importer) || catalog_out == NULL ||
        importer->frame_count == 0u || importer->page_count == 0u ||
        importer->fallback_asset_id == 0u) {
        return DAK_GAME_SPRITE_IMPORT_INVALID_ARGUMENT;
    }

    memset(catalog_out, 0, sizeof(*catalog_out));
    catalog_out->frames = importer->frames;
    catalog_out->frame_count = importer->frame_count;
    catalog_out->pages = importer->pages;
    catalog_out->page_count = importer->page_count;
    catalog_out->fallback_asset_id = importer->fallback_asset_id;

    status = dak_game_render_catalog_validate(catalog_out);
    return status == DAK_GAME_OK
        ? DAK_GAME_SPRITE_IMPORT_OK
        : DAK_GAME_SPRITE_IMPORT_CATALOG_INVALID;
}

const char *dak_game_sprite_import_status_name(DakGameSpriteImportStatus status) {
    switch (status) {
        case DAK_GAME_SPRITE_IMPORT_OK: return "ok";
        case DAK_GAME_SPRITE_IMPORT_INVALID_ARGUMENT: return "invalid sprite import argument";
        case DAK_GAME_SPRITE_IMPORT_UNSUPPORTED_FORMAT: return "unsupported image format or unavailable codec";
        case DAK_GAME_SPRITE_IMPORT_DECODE_FAILED: return "image data is malformed or could not be decoded";
        case DAK_GAME_SPRITE_IMPORT_RESOURCE_LIMIT: return "image exceeds bounded import resources";
        case DAK_GAME_SPRITE_IMPORT_CAPACITY: return "asset registry or render catalog capacity exceeded";
        case DAK_GAME_SPRITE_IMPORT_ASSET_REGISTRY_FAILED: return "asset registry rejected import lifecycle operation";
        case DAK_GAME_SPRITE_IMPORT_TEXTURE_UPLOAD_FAILED: return "platform texture provider rejected upload";
        case DAK_GAME_SPRITE_IMPORT_CATALOG_INVALID: return "render catalog validation failed";
        case DAK_GAME_SPRITE_IMPORT_ASSET_NOT_FOUND: return "sprite asset is not registered";
        case DAK_GAME_SPRITE_IMPORT_ASSET_IN_USE: return "sprite asset still has live references or a pending reload";
        case DAK_GAME_SPRITE_IMPORT_IO_FAILED: return "sprite file could not be read";
        case DAK_GAME_SPRITE_IMPORT_ROLLBACK_FAILED: return "sprite import failed and rollback was incomplete";
        default: return "unknown sprite import status";
    }
}
