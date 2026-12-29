#ifndef PYTYLIKI_HOPE_YOU_RISE_NATIVE_H
#define PYTYLIKI_HOPE_YOU_RISE_NATIVE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define PL_HYR_ABI_MAJOR 1u
#define PL_HYR_ABI_MINOR 0u
#define PL_HYR_TEXT_CAPACITY 129u
#define PL_HYR_SHA256_HEX_CAPACITY 65u
#define PL_HYR_SHA256_BYTES 32u
#define PL_HYR_MATRIX4_FLOATS 16u

typedef enum {
    PL_HYR_OK = 0,
    PL_HYR_INVALID_ARGUMENT = 1,
    PL_HYR_ABI_MISMATCH = 2,
    PL_HYR_LIMIT_EXCEEDED = 3,
    PL_HYR_CONFLICT = 4,
    PL_HYR_STALE_GENERATION = 5,
    PL_HYR_UNSUPPORTED = 6
} pl_hyr_status;

typedef enum {
    PL_HYR_API_WEBGPU = 1,
    PL_HYR_API_VULKAN = 2,
    PL_HYR_API_D3D12 = 3,
    PL_HYR_API_METAL = 4,
    PL_HYR_API_GLES3 = 5,
    PL_HYR_API_WEBGL2 = 6
} pl_hyr_target_api;

typedef enum {
    PL_HYR_PIPELINE_QUEUED = 1,
    PL_HYR_PIPELINE_COMPILING = 2,
    PL_HYR_PIPELINE_READY = 3,
    PL_HYR_PIPELINE_FAILED = 4,
    PL_HYR_PIPELINE_STALE = 5,
    PL_HYR_PIPELINE_RETIRING = 6
} pl_hyr_pipeline_state;

/*
 * Fixed-size metadata only. The record contains no device handle or authority.
 * A provider must still verify artifact bytes and its own device generation.
 */
typedef struct {
    uint32_t struct_size;
    uint16_t abi_major;
    uint16_t abi_minor;
    uint32_t target_api;
    uint32_t state;
    uint64_t backend_generation;
    uint64_t pipeline_generation;
    char logical_id[PL_HYR_TEXT_CAPACITY];
    char shader_sha256[PL_HYR_SHA256_HEX_CAPACITY];
    char layout_sha256[PL_HYR_SHA256_HEX_CAPACITY];
    char compiler_revision[PL_HYR_TEXT_CAPACITY];
    char driver_revision[PL_HYR_TEXT_CAPACITY];
    char variant_sha256[PL_HYR_SHA256_HEX_CAPACITY];
} pl_hyr_pipeline;

pl_hyr_status pl_hyr_pipeline_validate(const pl_hyr_pipeline *pipeline);
int pl_hyr_pipeline_transition_allowed(pl_hyr_pipeline_state previous,
                                      pl_hyr_pipeline_state next);
int pl_hyr_pipeline_usable(const pl_hyr_pipeline *pipeline,
                           pl_hyr_target_api expected_api,
                           uint64_t backend_generation);
int pl_hyr_pipeline_cache_key_matches(const pl_hyr_pipeline *left,
                                      const pl_hyr_pipeline *right);
int pl_hyr_hot_reload_compatible(const pl_hyr_pipeline *active,
                                 const pl_hyr_pipeline *candidate);

typedef struct {
    uint64_t slot;
    uint64_t generation;
} pl_hyr_entity_handle;

typedef enum {
    PL_HYR_VISUAL_SPRITE = 1,
    PL_HYR_VISUAL_TILEMAP = 2,
    PL_HYR_VISUAL_VECTOR = 3,
    PL_HYR_VISUAL_MESH = 4,
    PL_HYR_VISUAL_GAUSSIAN_SPLAT = 5
} pl_hyr_visual_kind;

/*
 * Render-facing structure-of-arrays projection. This does not replace the
 * DAK simulation ECS. Matrices are row-major 4x4, column-vector transforms.
 * Every pointed-to array remains caller-owned and valid for the call.
 */
typedef struct {
    uint32_t struct_size;
    uint16_t abi_major;
    uint16_t abi_minor;
    uint64_t world_generation;
    size_t count;
    size_t capacity;
    const pl_hyr_entity_handle *entities;
    const float *transform_matrices;
    const uint64_t *resource_ids;
    const uint64_t *material_ids;
    const uint32_t *visual_kinds;
    const int32_t *render_layers;
} pl_hyr_scene_soa;

pl_hyr_status pl_hyr_scene_soa_validate(const pl_hyr_scene_soa *scene,
                                        size_t maximum_entities);

typedef enum {
    PL_HYR_COMPRESSION_NONE = 0,
    PL_HYR_COMPRESSION_BASIS_ETC1S = 1,
    PL_HYR_COMPRESSION_BASIS_UASTC = 2,
    PL_HYR_COMPRESSION_ZSTD = 3,
    PL_HYR_COMPRESSION_MESHOPT = 4,
    PL_HYR_COMPRESSION_SPZ2_EXPERIMENTAL = 5
} pl_hyr_compression;

typedef struct {
    uint64_t chunk_id;
    uint64_t offset;
    uint64_t stored_bytes;
    uint64_t decoded_bytes;
    uint32_t alignment;
    uint32_t priority;
    uint32_t compression;
    uint8_t sha256[PL_HYR_SHA256_BYTES];
} pl_hyr_asset_chunk;

pl_hyr_status pl_hyr_asset_chunk_validate(const pl_hyr_asset_chunk *chunk);
pl_hyr_status pl_hyr_asset_package_validate(
    const pl_hyr_asset_chunk *chunks,
    size_t chunk_count,
    size_t maximum_chunks,
    uint64_t stored_budget,
    uint64_t decoded_budget,
    uint64_t *stored_total,
    uint64_t *decoded_total);

typedef struct {
    uint64_t request_id;
    uint64_t package_generation;
    uint64_t chunk_id;
    uint32_t priority;
    uint64_t deadline_tick;
    uint64_t transfer_bytes;
} pl_hyr_stream_request;

/*
 * Requests are already ordered by priority descending, deadline ascending,
 * then request_id ascending. The validator does not create a queue or perform I/O.
 */
pl_hyr_status pl_hyr_stream_batch_validate(
    const pl_hyr_stream_request *requests,
    size_t request_count,
    size_t maximum_requests,
    uint64_t package_generation,
    uint64_t current_tick,
    uint64_t transfer_budget,
    uint64_t *transfer_total);

const char *pl_hyr_status_name(pl_hyr_status status);

#ifdef __cplusplus
}
#endif

#endif
