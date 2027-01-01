#ifndef DAK_GAME_SPRITE_IMPORT_H
#define DAK_GAME_SPRITE_IMPORT_H

#include "dak/game/assets.h"
#include "dak/game/render.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_GAME_SPRITE_IMPORT_ABI_VERSION 1u
#define DAK_GAME_SPRITE_IMPORT_MAX_DIMENSION 4096u
#define DAK_GAME_SPRITE_IMPORT_MAX_PIXELS UINT64_C(16777216)
#define DAK_GAME_SPRITE_IMPORT_MAX_ENCODED_BYTES (UINT64_C(64) * 1024u * 1024u)
#define DAK_GAME_SPRITE_IMPORT_MAX_BATCH 128u
#define DAK_GAME_SPRITE_IMPORT_MAX_BATCH_BYTES (UINT64_C(256) * 1024u * 1024u)
#define DAK_GAME_SPRITE_IMPORT_MAX_CATALOG_ENTRIES 65536u
#define DAK_GAME_ASSET_KIND_SPRITE UINT32_C(0x53505254) /* SPRT */

typedef enum DakGameSpriteImportStatus {
    DAK_GAME_SPRITE_IMPORT_OK = 0,
    DAK_GAME_SPRITE_IMPORT_INVALID_ARGUMENT = 1,
    DAK_GAME_SPRITE_IMPORT_UNSUPPORTED_FORMAT = 2,
    DAK_GAME_SPRITE_IMPORT_DECODE_FAILED = 3,
    DAK_GAME_SPRITE_IMPORT_RESOURCE_LIMIT = 4,
    DAK_GAME_SPRITE_IMPORT_CAPACITY = 5,
    DAK_GAME_SPRITE_IMPORT_ASSET_REGISTRY_FAILED = 6,
    DAK_GAME_SPRITE_IMPORT_TEXTURE_UPLOAD_FAILED = 7,
    DAK_GAME_SPRITE_IMPORT_CATALOG_INVALID = 8,
    DAK_GAME_SPRITE_IMPORT_ASSET_NOT_FOUND = 9,
    DAK_GAME_SPRITE_IMPORT_ASSET_IN_USE = 10,
    DAK_GAME_SPRITE_IMPORT_IO_FAILED = 11,
    DAK_GAME_SPRITE_IMPORT_ROLLBACK_FAILED = 12
} DakGameSpriteImportStatus;

typedef struct DakGameSpriteDecodedImage {
    uint32_t width;
    uint32_t height;
    uint32_t stride_bytes;
    uint8_t *rgba;
} DakGameSpriteDecodedImage;

typedef struct DakGameSpritePixelsView {
    uint64_t asset_id;
    uint64_t version;
    uint32_t width;
    uint32_t height;
    uint32_t stride_bytes;
    const uint8_t *rgba;
} DakGameSpritePixelsView;

/*
 * The provider is the platform boundary. upload_rgba8 receives premultiplied
 * RGBA8 pixels and must return a resident texture-array set/layer. All images
 * in one import batch have identical dimensions; a provider may place them
 * in consecutive layers of the same array. destroy_rgba8 releases that layer.
 */
typedef struct DakGameSpriteTextureProvider {
    void *user_data;
    DakGameSpriteImportStatus (*upload_rgba8)(
        void *user_data,
        const uint8_t *premultiplied_rgba,
        uint32_t width,
        uint32_t height,
        uint32_t stride_bytes,
        uint32_t *texture_set_id_out,
        uint32_t *texture_layer_out,
        uint16_t *mip_levels_out
    );
    void (*destroy_rgba8)(
        void *user_data,
        uint32_t texture_set_id,
        uint32_t texture_layer
    );
} DakGameSpriteTextureProvider;

typedef struct DakGameSpriteImporterConfig {
    DakGameAssetRegistry *asset_registry;
    DakGameRenderFrame *frames;
    size_t frame_capacity;
    DakGameRenderPage *pages;
    size_t page_capacity;
    uint32_t first_page_id;
    uint64_t fallback_asset_id;
    DakGameSpriteTextureProvider texture_provider;
} DakGameSpriteImporterConfig;

typedef struct DakGameSpriteImporter {
    DakGameAssetRegistry *asset_registry;
    DakGameRenderFrame *frames;
    size_t frame_count;
    size_t frame_capacity;
    DakGameRenderPage *pages;
    size_t page_count;
    size_t page_capacity;
    uint32_t next_page_id;
    uint64_t fallback_asset_id;
    DakGameSpriteTextureProvider texture_provider;
    uint32_t initialized;
} DakGameSpriteImporter;

typedef struct DakGameSpriteImportResult {
    DakGameAssetHandle asset_handle;
    uint64_t asset_id;
    uint64_t version;
    uint64_t content_hash;
    uint32_t page_id;
    uint32_t texture_set_id;
    uint32_t texture_layer;
    uint32_t width;
    uint32_t height;
    uint16_t mip_levels;
    uint16_t reserved;
} DakGameSpriteImportResult;

/* Decodes PNG/WebP when the corresponding system codec was found at build
 * time. BMP (24-bit BI_RGB) and TGA (24/32-bit true-colour) are built in.
 * Returned memory is owned by the decoded image and released with free_image. */
DakGameSpriteImportStatus dak_game_sprite_decode_memory(
    const uint8_t *encoded_bytes,
    size_t encoded_size,
    DakGameSpriteDecodedImage *image_out
);
void dak_game_sprite_decoded_image_free(DakGameSpriteDecodedImage *image);

/* The importer owns only metadata arrays supplied by the caller. Import,
 * catalog publication and texture upload must run outside the render loop. */
DakGameSpriteImportStatus dak_game_sprite_importer_init(
    DakGameSpriteImporter *importer,
    const DakGameSpriteImporterConfig *config
);

/* Register already-decoded pixels. Straight-alpha RGBA8 is accepted and
 * converted to premultiplied alpha before texture upload. */
DakGameSpriteImportStatus dak_game_sprite_import_rgba8(
    DakGameSpriteImporter *importer,
    const DakGameSpritePixelsView *source,
    DakGameSpriteImportResult *result_out
);

/* Register an ordered batch of already-normalized RGBA8 images. Asset IDs may
 * be in any order; the resulting render frame table is kept sorted. The batch
 * is committed as one catalog change or rolled back on failure. */
DakGameSpriteImportStatus dak_game_sprite_import_batch_rgba8(
    DakGameSpriteImporter *importer,
    const DakGameSpritePixelsView *sources,
    size_t source_count,
    DakGameSpriteImportResult *results_out,
    size_t result_capacity
);

/* Convenience path: decode one encoded image, then register/upload it. */
DakGameSpriteImportStatus dak_game_sprite_import_memory(
    DakGameSpriteImporter *importer,
    uint64_t asset_id,
    uint64_t version,
    const uint8_t *encoded_bytes,
    size_t encoded_size,
    DakGameSpriteImportResult *result_out
);

/* User-space convenience for a path selected by the host file picker. */
DakGameSpriteImportStatus dak_game_sprite_import_file(
    DakGameSpriteImporter *importer,
    uint64_t asset_id,
    uint64_t version,
    const char *path,
    DakGameSpriteImportResult *result_out
);

/* Removes the asset from the registry and immutable render-catalog source
 * arrays. Removal is refused while the asset has live references. */
DakGameSpriteImportStatus dak_game_sprite_import_remove(
    DakGameSpriteImporter *importer,
    uint64_t asset_id
);

/* Build a catalog snapshot over the importer's caller-owned tables. The host
 * publishes this snapshot at a frame boundary; do not mutate it concurrently. */
DakGameSpriteImportStatus dak_game_sprite_importer_catalog(
    const DakGameSpriteImporter *importer,
    DakGameRenderCatalog *catalog_out
);

const char *dak_game_sprite_import_status_name(DakGameSpriteImportStatus status);

#ifdef __cplusplus
}
#endif

#endif
