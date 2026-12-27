#include "hope_you_rise_native.h"

#ifdef NDEBUG
#undef NDEBUG
#endif

#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <string.h>

static void fill_digest(char destination[PL_HYR_SHA256_HEX_CAPACITY], char value) {
    memset(destination, value, PL_HYR_SHA256_HEX_CAPACITY - 1u);
    destination[PL_HYR_SHA256_HEX_CAPACITY - 1u] = '\0';
}

static pl_hyr_pipeline make_pipeline(uint64_t generation, char shader) {
    pl_hyr_pipeline pipeline;
    memset(&pipeline, 0, sizeof(pipeline));
    pipeline.struct_size = (uint32_t)sizeof(pipeline);
    pipeline.abi_major = PL_HYR_ABI_MAJOR;
    pipeline.abi_minor = PL_HYR_ABI_MINOR;
    pipeline.target_api = PL_HYR_API_WEBGPU;
    pipeline.state = PL_HYR_PIPELINE_READY;
    pipeline.backend_generation = 7u;
    pipeline.pipeline_generation = generation;
    (void)strcpy(pipeline.logical_id, "main-pbr");
    fill_digest(pipeline.shader_sha256, shader);
    fill_digest(pipeline.layout_sha256, 'b');
    (void)strcpy(pipeline.compiler_revision, "reaper-shaderc-1");
    (void)strcpy(pipeline.driver_revision, "webgpu-provider-7");
    fill_digest(pipeline.variant_sha256, 'c');
    return pipeline;
}

static void test_pipeline_lifecycle_and_hot_reload(void) {
    pl_hyr_pipeline active = make_pipeline(1u, 'a');
    pl_hyr_pipeline candidate = make_pipeline(2u, 'd');
    pl_hyr_pipeline incompatible = candidate;

    assert(pl_hyr_pipeline_validate(&active) == PL_HYR_OK);
    assert(pl_hyr_pipeline_usable(&active, PL_HYR_API_WEBGPU, 7u));
    assert(!pl_hyr_pipeline_usable(&active, PL_HYR_API_VULKAN, 7u));
    assert(!pl_hyr_pipeline_usable(&active, PL_HYR_API_WEBGPU, 8u));
    assert(pl_hyr_pipeline_transition_allowed(PL_HYR_PIPELINE_QUEUED,
                                              PL_HYR_PIPELINE_COMPILING));
    assert(pl_hyr_pipeline_transition_allowed(PL_HYR_PIPELINE_COMPILING,
                                              PL_HYR_PIPELINE_READY));
    assert(!pl_hyr_pipeline_transition_allowed(PL_HYR_PIPELINE_QUEUED,
                                               PL_HYR_PIPELINE_READY));
    assert(!pl_hyr_pipeline_transition_allowed(PL_HYR_PIPELINE_RETIRING,
                                               PL_HYR_PIPELINE_QUEUED));
    assert(pl_hyr_pipeline_cache_key_matches(&active, &active));
    assert(!pl_hyr_pipeline_cache_key_matches(&active, &candidate));
    assert(pl_hyr_hot_reload_compatible(&active, &candidate));

    (void)strcpy(incompatible.layout_sha256, "eeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeee");
    assert(!pl_hyr_hot_reload_compatible(&active, &incompatible));
    candidate.pipeline_generation = active.pipeline_generation;
    assert(!pl_hyr_hot_reload_compatible(&active, &candidate));
    active.shader_sha256[0] = 'G';
    assert(pl_hyr_pipeline_validate(&active) == PL_HYR_INVALID_ARGUMENT);
}

static void test_render_scene_soa_validation(void) {
    pl_hyr_entity_handle entities[2] = {{0u, 1u}, {2u, 3u}};
    float matrices[2u * PL_HYR_MATRIX4_FLOATS] = {0.0f};
    uint64_t resources[2] = {100u, 101u};
    uint64_t materials[2] = {0u, 201u};
    uint32_t visuals[2] = {PL_HYR_VISUAL_SPRITE, PL_HYR_VISUAL_MESH};
    int32_t layers[2] = {0, 1};
    pl_hyr_scene_soa scene;
    size_t i;

    for (i = 0u; i < 2u; ++i) {
        matrices[i * PL_HYR_MATRIX4_FLOATS + 0u] = 1.0f;
        matrices[i * PL_HYR_MATRIX4_FLOATS + 5u] = 1.0f;
        matrices[i * PL_HYR_MATRIX4_FLOATS + 10u] = 1.0f;
        matrices[i * PL_HYR_MATRIX4_FLOATS + 15u] = 1.0f;
    }
    memset(&scene, 0, sizeof(scene));
    scene.struct_size = (uint32_t)sizeof(scene);
    scene.abi_major = PL_HYR_ABI_MAJOR;
    scene.world_generation = 4u;
    scene.count = 2u;
    scene.capacity = 8u;
    scene.entities = entities;
    scene.transform_matrices = matrices;
    scene.resource_ids = resources;
    scene.material_ids = materials;
    scene.visual_kinds = visuals;
    scene.render_layers = layers;

    assert(pl_hyr_scene_soa_validate(&scene, 8u) == PL_HYR_OK);
    assert(pl_hyr_scene_soa_validate(&scene, 1u) == PL_HYR_LIMIT_EXCEEDED);
    entities[1].slot = entities[0].slot;
    assert(pl_hyr_scene_soa_validate(&scene, 8u) == PL_HYR_INVALID_ARGUMENT);
    entities[1].slot = 2u;
    matrices[3] = NAN;
    assert(pl_hyr_scene_soa_validate(&scene, 8u) == PL_HYR_INVALID_ARGUMENT);
}

static pl_hyr_asset_chunk make_chunk(uint64_t id, uint64_t offset,
                                     uint64_t stored, uint64_t decoded) {
    pl_hyr_asset_chunk chunk;
    memset(&chunk, 0, sizeof(chunk));
    chunk.chunk_id = id;
    chunk.offset = offset;
    chunk.stored_bytes = stored;
    chunk.decoded_bytes = decoded;
    chunk.alignment = 16u;
    chunk.priority = 100u;
    chunk.compression = PL_HYR_COMPRESSION_BASIS_UASTC;
    memset(chunk.sha256, 0xA5, sizeof(chunk.sha256));
    return chunk;
}

static void test_asset_package_ranges_and_budgets(void) {
    pl_hyr_asset_chunk chunks[2] = {
        make_chunk(10u, 0u, 128u, 256u),
        make_chunk(11u, 128u, 64u, 128u)
    };
    uint64_t stored_total = 0u;
    uint64_t decoded_total = 0u;

    assert(pl_hyr_asset_package_validate(chunks, 2u, 8u, 512u, 1024u,
                                         &stored_total, &decoded_total) == PL_HYR_OK);
    assert(stored_total == 192u && decoded_total == 384u);
    chunks[1].offset = 64u;
    assert(pl_hyr_asset_package_validate(chunks, 2u, 8u, 512u, 1024u,
                                         NULL, NULL) == PL_HYR_CONFLICT);
    chunks[1].offset = 128u;
    assert(pl_hyr_asset_package_validate(chunks, 2u, 8u, 128u, 1024u,
                                         NULL, NULL) == PL_HYR_LIMIT_EXCEEDED);
    chunks[1].offset = 130u;
    assert(pl_hyr_asset_chunk_validate(&chunks[1]) == PL_HYR_INVALID_ARGUMENT);
    chunks[1].offset = 128u;
    chunks[1].chunk_id = chunks[0].chunk_id;
    assert(pl_hyr_asset_package_validate(chunks, 2u, 8u, 512u, 1024u,
                                         NULL, NULL) == PL_HYR_CONFLICT);
}

static void test_stream_batch_order_and_generation(void) {
    const pl_hyr_stream_request sorted[3] = {
        {1u, 3u, 10u, 100u, 40u, 128u},
        {2u, 3u, 11u, 100u, 40u, 64u},
        {3u, 3u, 12u, 90u, 30u, 32u}
    };
    pl_hyr_stream_request reversed[2] = {sorted[1], sorted[0]};
    uint64_t transfer_total = 0u;

    assert(pl_hyr_stream_batch_validate(sorted, 3u, 8u, 3u, 20u, 256u,
                                        &transfer_total) == PL_HYR_OK);
    assert(transfer_total == 224u);
    assert(pl_hyr_stream_batch_validate(reversed, 2u, 8u, 3u, 20u, 256u,
                                        NULL) == PL_HYR_INVALID_ARGUMENT);
    assert(pl_hyr_stream_batch_validate(sorted, 3u, 8u, 4u, 20u, 256u,
                                        NULL) == PL_HYR_STALE_GENERATION);
    assert(pl_hyr_stream_batch_validate(sorted, 3u, 8u, 3u, 20u, 100u,
                                        NULL) == PL_HYR_LIMIT_EXCEEDED);

    {
        pl_hyr_stream_request malformed[1] = {sorted[0]};
        malformed[0].request_id = 0u;
        assert(pl_hyr_stream_batch_validate(malformed, 1u, 8u, 3u, 20u, 256u,
                                            NULL) == PL_HYR_INVALID_ARGUMENT);
        malformed[0] = sorted[0];
        malformed[0].package_generation = 2u;
        assert(pl_hyr_stream_batch_validate(malformed, 1u, 8u, 3u, 20u, 256u,
                                            NULL) == PL_HYR_STALE_GENERATION);
        malformed[0] = sorted[0];
        assert(pl_hyr_stream_batch_validate(malformed, 1u, 8u, 3u, 41u, 256u,
                                            NULL) == PL_HYR_LIMIT_EXCEEDED);
    }
}

int main(void) {
    test_pipeline_lifecycle_and_hot_reload();
    test_render_scene_soa_validation();
    test_asset_package_ranges_and_budgets();
    test_stream_batch_order_and_generation();
    assert(strcmp(pl_hyr_status_name(PL_HYR_OK), "ok") == 0);
    return 0;
}
