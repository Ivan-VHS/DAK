#include "hope_you_rise_native.h"

#include <float.h>
#include <string.h>

static int text_buffer_valid(const char *text, size_t capacity) {
    size_t i;
    if (text == NULL || capacity < 2u) return 0;
    for (i = 0u; i < capacity; ++i) {
        if (text[i] == '\0') return i > 0u;
    }
    return 0;
}

static int digest_hex_valid(const char *digest) {
    size_t i;
    if (!text_buffer_valid(digest, PL_HYR_SHA256_HEX_CAPACITY)) return 0;
    if (digest[PL_HYR_SHA256_HEX_CAPACITY - 1u] != '\0') return 0;
    for (i = 0u; i < PL_HYR_SHA256_HEX_CAPACITY - 1u; ++i) {
        const char value = digest[i];
        if (!((value >= '0' && value <= '9') ||
              (value >= 'a' && value <= 'f') ||
              (value >= 'A' && value <= 'F'))) return 0;
    }
    return 1;
}

static int target_api_valid(uint32_t api) {
    return api >= (uint32_t)PL_HYR_API_WEBGPU &&
        api <= (uint32_t)PL_HYR_API_WEBGL2;
}

static int pipeline_state_valid(uint32_t state) {
    return state >= (uint32_t)PL_HYR_PIPELINE_QUEUED &&
        state <= (uint32_t)PL_HYR_PIPELINE_RETIRING;
}

pl_hyr_status pl_hyr_pipeline_validate(const pl_hyr_pipeline *pipeline) {
    if (pipeline == NULL) return PL_HYR_INVALID_ARGUMENT;
    if (pipeline->struct_size < (uint32_t)sizeof(*pipeline) ||
        pipeline->abi_major != PL_HYR_ABI_MAJOR) return PL_HYR_ABI_MISMATCH;
    if (!target_api_valid(pipeline->target_api) ||
        !pipeline_state_valid(pipeline->state) ||
        pipeline->backend_generation == 0u ||
        pipeline->pipeline_generation == 0u ||
        !text_buffer_valid(pipeline->logical_id, sizeof(pipeline->logical_id)) ||
        !digest_hex_valid(pipeline->shader_sha256) ||
        !digest_hex_valid(pipeline->layout_sha256) ||
        !text_buffer_valid(pipeline->compiler_revision, sizeof(pipeline->compiler_revision)) ||
        !text_buffer_valid(pipeline->driver_revision, sizeof(pipeline->driver_revision)) ||
        !digest_hex_valid(pipeline->variant_sha256)) return PL_HYR_INVALID_ARGUMENT;
    return PL_HYR_OK;
}

int pl_hyr_pipeline_transition_allowed(pl_hyr_pipeline_state previous,
                                      pl_hyr_pipeline_state next) {
    if (previous == next) return 0;
    switch (previous) {
        case PL_HYR_PIPELINE_QUEUED:
            return next == PL_HYR_PIPELINE_COMPILING ||
                next == PL_HYR_PIPELINE_FAILED || next == PL_HYR_PIPELINE_STALE;
        case PL_HYR_PIPELINE_COMPILING:
            return next == PL_HYR_PIPELINE_READY ||
                next == PL_HYR_PIPELINE_FAILED || next == PL_HYR_PIPELINE_STALE;
        case PL_HYR_PIPELINE_READY:
            return next == PL_HYR_PIPELINE_STALE || next == PL_HYR_PIPELINE_RETIRING;
        case PL_HYR_PIPELINE_FAILED:
        case PL_HYR_PIPELINE_STALE:
            return next == PL_HYR_PIPELINE_QUEUED || next == PL_HYR_PIPELINE_RETIRING;
        case PL_HYR_PIPELINE_RETIRING:
        default:
            return 0;
    }
}

int pl_hyr_pipeline_usable(const pl_hyr_pipeline *pipeline,
                           pl_hyr_target_api expected_api,
                           uint64_t backend_generation) {
    if (pl_hyr_pipeline_validate(pipeline) != PL_HYR_OK) return 0;
    return pipeline->state == (uint32_t)PL_HYR_PIPELINE_READY &&
        pipeline->target_api == (uint32_t)expected_api &&
        pipeline->backend_generation == backend_generation;
}

int pl_hyr_pipeline_cache_key_matches(const pl_hyr_pipeline *left,
                                      const pl_hyr_pipeline *right) {
    if (pl_hyr_pipeline_validate(left) != PL_HYR_OK ||
        pl_hyr_pipeline_validate(right) != PL_HYR_OK) return 0;
    return left->target_api == right->target_api &&
        strcmp(left->shader_sha256, right->shader_sha256) == 0 &&
        strcmp(left->layout_sha256, right->layout_sha256) == 0 &&
        strcmp(left->compiler_revision, right->compiler_revision) == 0 &&
        strcmp(left->driver_revision, right->driver_revision) == 0 &&
        left->backend_generation == right->backend_generation &&
        strcmp(left->variant_sha256, right->variant_sha256) == 0;
}

int pl_hyr_hot_reload_compatible(const pl_hyr_pipeline *active,
                                 const pl_hyr_pipeline *candidate) {
    if (pl_hyr_pipeline_validate(active) != PL_HYR_OK ||
        pl_hyr_pipeline_validate(candidate) != PL_HYR_OK) return 0;
    return active->state == (uint32_t)PL_HYR_PIPELINE_READY &&
        candidate->state == (uint32_t)PL_HYR_PIPELINE_READY &&
        strcmp(active->logical_id, candidate->logical_id) == 0 &&
        active->target_api == candidate->target_api &&
        strcmp(active->layout_sha256, candidate->layout_sha256) == 0 &&
        active->backend_generation == candidate->backend_generation &&
        strcmp(active->variant_sha256, candidate->variant_sha256) == 0 &&
        candidate->pipeline_generation > active->pipeline_generation;
}

static int finite_float(float value) {
    return value == value && value <= FLT_MAX && value >= -FLT_MAX;
}

static int visual_kind_valid(uint32_t kind) {
    return kind >= (uint32_t)PL_HYR_VISUAL_SPRITE &&
        kind <= (uint32_t)PL_HYR_VISUAL_GAUSSIAN_SPLAT;
}

pl_hyr_status pl_hyr_scene_soa_validate(const pl_hyr_scene_soa *scene,
                                        size_t maximum_entities) {
    size_t i;
    uint64_t previous_slot = 0u;
    if (scene == NULL || maximum_entities == 0u) return PL_HYR_INVALID_ARGUMENT;
    if (scene->struct_size < (uint32_t)sizeof(*scene) ||
        scene->abi_major != PL_HYR_ABI_MAJOR) return PL_HYR_ABI_MISMATCH;
    if (scene->world_generation == 0u ||
        scene->capacity == 0u ||
        scene->capacity > maximum_entities ||
        scene->count > scene->capacity) return PL_HYR_LIMIT_EXCEEDED;
    if (scene->count == 0u) return PL_HYR_OK;
    if (scene->entities == NULL || scene->transform_matrices == NULL ||
        scene->resource_ids == NULL || scene->material_ids == NULL ||
        scene->visual_kinds == NULL || scene->render_layers == NULL) {
        return PL_HYR_INVALID_ARGUMENT;
    }

    for (i = 0u; i < scene->count; ++i) {
        const pl_hyr_entity_handle *entity = &scene->entities[i];
        size_t matrix_index;
        if (entity->slot >= (uint64_t)maximum_entities || entity->generation == 0u ||
            (i > 0u && entity->slot <= previous_slot) ||
            scene->resource_ids[i] == 0u ||
            !visual_kind_valid(scene->visual_kinds[i])) return PL_HYR_INVALID_ARGUMENT;
        previous_slot = entity->slot;
        for (matrix_index = 0u; matrix_index < PL_HYR_MATRIX4_FLOATS; ++matrix_index) {
            if (!finite_float(scene->transform_matrices[
                    i * PL_HYR_MATRIX4_FLOATS + matrix_index])) {
                return PL_HYR_INVALID_ARGUMENT;
            }
        }
    }
    return PL_HYR_OK;
}

static int compression_valid(uint32_t compression) {
    return compression <= (uint32_t)PL_HYR_COMPRESSION_SPZ2_EXPERIMENTAL;
}

pl_hyr_status pl_hyr_asset_chunk_validate(const pl_hyr_asset_chunk *chunk) {
    if (chunk == NULL) return PL_HYR_INVALID_ARGUMENT;
    if (chunk->chunk_id == 0u || chunk->stored_bytes == 0u ||
        chunk->decoded_bytes == 0u || chunk->alignment == 0u ||
        (chunk->alignment & (chunk->alignment - 1u)) != 0u ||
        chunk->offset % (uint64_t)chunk->alignment != 0u ||
        chunk->stored_bytes > UINT64_MAX - chunk->offset ||
        !compression_valid(chunk->compression)) return PL_HYR_INVALID_ARGUMENT;
    return PL_HYR_OK;
}

pl_hyr_status pl_hyr_asset_package_validate(
    const pl_hyr_asset_chunk *chunks,
    size_t chunk_count,
    size_t maximum_chunks,
    uint64_t stored_budget,
    uint64_t decoded_budget,
    uint64_t *stored_total,
    uint64_t *decoded_total) {
    size_t i;
    uint64_t stored_sum = 0u;
    uint64_t decoded_sum = 0u;
    if (maximum_chunks == 0u || stored_budget == 0u || decoded_budget == 0u ||
        (chunk_count > 0u && chunks == NULL)) return PL_HYR_INVALID_ARGUMENT;
    if (chunk_count == 0u || chunk_count > maximum_chunks) return PL_HYR_LIMIT_EXCEEDED;

    for (i = 0u; i < chunk_count; ++i) {
        size_t j;
        const pl_hyr_asset_chunk *chunk = &chunks[i];
        pl_hyr_status status = pl_hyr_asset_chunk_validate(chunk);
        if (status != PL_HYR_OK) return status;
        if (chunk->stored_bytes > stored_budget - stored_sum ||
            chunk->decoded_bytes > decoded_budget - decoded_sum) {
            return PL_HYR_LIMIT_EXCEEDED;
        }
        stored_sum += chunk->stored_bytes;
        decoded_sum += chunk->decoded_bytes;

        for (j = i + 1u; j < chunk_count; ++j) {
            const pl_hyr_asset_chunk *other = &chunks[j];
            uint64_t chunk_end;
            uint64_t other_end;
            status = pl_hyr_asset_chunk_validate(other);
            if (status != PL_HYR_OK) return status;
            if (chunk->chunk_id == other->chunk_id) return PL_HYR_CONFLICT;
            chunk_end = chunk->offset + chunk->stored_bytes;
            other_end = other->offset + other->stored_bytes;
            if (chunk->offset < other_end && other->offset < chunk_end) {
                return PL_HYR_CONFLICT;
            }
        }
    }

    if (stored_total != NULL) *stored_total = stored_sum;
    if (decoded_total != NULL) *decoded_total = decoded_sum;
    return PL_HYR_OK;
}

pl_hyr_status pl_hyr_stream_batch_validate(
    const pl_hyr_stream_request *requests,
    size_t request_count,
    size_t maximum_requests,
    uint64_t package_generation,
    uint64_t current_tick,
    uint64_t transfer_budget,
    uint64_t *transfer_total) {
    size_t i;
    uint64_t total = 0u;
    if (maximum_requests == 0u || package_generation == 0u ||
        transfer_budget == 0u ||
        (request_count > 0u && requests == NULL)) return PL_HYR_INVALID_ARGUMENT;
    if (request_count > maximum_requests) return PL_HYR_LIMIT_EXCEEDED;

    for (i = 0u; i < request_count; ++i) {
        size_t j;
        const pl_hyr_stream_request *request = &requests[i];
        if (request->request_id == 0u || request->chunk_id == 0u ||
            request->transfer_bytes == 0u) return PL_HYR_INVALID_ARGUMENT;
        if (request->package_generation != package_generation) {
            return PL_HYR_STALE_GENERATION;
        }
        if (request->deadline_tick < current_tick) return PL_HYR_LIMIT_EXCEEDED;
        if (request->transfer_bytes > transfer_budget - total) {
            return PL_HYR_LIMIT_EXCEEDED;
        }
        total += request->transfer_bytes;
        for (j = 0u; j < i; ++j) {
            if (requests[j].request_id == request->request_id) return PL_HYR_CONFLICT;
        }
        if (i > 0u) {
            const pl_hyr_stream_request *previous = &requests[i - 1u];
            if (request->priority > previous->priority ||
                (request->priority == previous->priority &&
                 request->deadline_tick < previous->deadline_tick) ||
                (request->priority == previous->priority &&
                 request->deadline_tick == previous->deadline_tick &&
                 request->request_id <= previous->request_id)) {
                return PL_HYR_INVALID_ARGUMENT;
            }
        }
    }

    if (transfer_total != NULL) *transfer_total = total;
    return PL_HYR_OK;
}

const char *pl_hyr_status_name(pl_hyr_status status) {
    switch (status) {
        case PL_HYR_OK: return "ok";
        case PL_HYR_INVALID_ARGUMENT: return "invalid-argument";
        case PL_HYR_ABI_MISMATCH: return "abi-mismatch";
        case PL_HYR_LIMIT_EXCEEDED: return "limit-exceeded";
        case PL_HYR_CONFLICT: return "conflict";
        case PL_HYR_STALE_GENERATION: return "stale-generation";
        case PL_HYR_UNSUPPORTED: return "unsupported";
        default: return "unknown";
    }
}
