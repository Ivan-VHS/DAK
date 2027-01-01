#include "innovation_core.h"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <string.h>

static void fill_digest(char out[MORA_INNOVATION_SHA256_HEX_SIZE])
{
    for (size_t i = 0u; i < 64u; ++i) out[i] = 'a';
    out[64] = '\0';
}

int main(void)
{
    mora_tile_plan plan = {0};
    assert(mora_plan_window_tiles(1440u, 900u, 4u, 16u, &plan) == MORA_INNOVATION_OK);
    assert(plan.count == 4u);
    assert(mora_plan_window_tiles(120u, 80u, 4u, 12u, &plan) == MORA_INNOVATION_INVALID_ARGUMENT);
    assert(mora_plan_window_tiles(1440u, 900u, 9u, 12u, &plan) == MORA_INNOVATION_INVALID_ARGUMENT);
    assert(mora_attention_density(0u, 0u, 0u) == 0u);
    assert(mora_attention_density(2u, 1u, 3u) == 36u);
    assert(mora_attention_density(UINT32_MAX, UINT32_MAX, UINT32_MAX) == 100u);

    mora_chrono_descriptor chrono = {0};
    chrono.id = 1u; chrono.timestamp_ms = 1u; chrono.size_bytes = 1024u;
    (void)snprintf(chrono.display_name, sizeof(chrono.display_name), "notes.txt");
    fill_digest(chrono.sha256_hex);
    assert(mora_chrono_validate(&chrono, MORA_INNOVATION_MAX_CHRONO_FILE_BYTES) == MORA_INNOVATION_OK);
    chrono.size_bytes = MORA_INNOVATION_MAX_CHRONO_FILE_BYTES + 1u;
    assert(mora_chrono_validate(&chrono, MORA_INNOVATION_MAX_CHRONO_FILE_BYTES) == MORA_INNOVATION_LIMIT_EXCEEDED);
    chrono.size_bytes = 1u;
    (void)snprintf(chrono.display_name, sizeof(chrono.display_name), "../escape");
    assert(mora_chrono_validate(&chrono, MORA_INNOVATION_MAX_CHRONO_FILE_BYTES) == MORA_INNOVATION_INVALID_ARGUMENT);

    mora_sandbox_request sandbox = {100u, 512u, 2048u, 4u};
    assert(mora_sandbox_validate(&sandbox) == MORA_INNOVATION_OK);
    sandbox.memory_mib = 32u;
    assert(mora_sandbox_validate(&sandbox) == MORA_INNOVATION_LIMIT_EXCEEDED);

    int64_t position = 0, velocity = 100000;
    assert(mora_kinetic_step(&position, &velocity, 50u, 5000u) == MORA_INNOVATION_OK);
    assert(position == 5000 && velocity == 97500);
    const int64_t before = position;
    assert(mora_kinetic_step(&position, &velocity, 101u, 5000u) == MORA_INNOVATION_INVALID_ARGUMENT);
    assert(position == before);

    const mora_spatial_zone zones[] = {{1u,-500,0,250},{2u,500,0,250},{3u,0,600,-250}};
    assert(mora_spatial_scene_validate(zones, 3u) == MORA_INNOVATION_OK);
    const mora_spatial_zone duplicate[] = {{1u,0,0,0},{1u,1,1,1}};
    assert(mora_spatial_scene_validate(duplicate, 2u) == MORA_INNOVATION_INVALID_ARGUMENT);

    mora_peer_offer offer = {0};
    offer.version = 1u;
    (void)snprintf(offer.peer_id, sizeof(offer.peer_id), "mora-peer-2");
    offer.expires_at_ms = 5000u;
    offer.requested_capabilities = UINT64_C(3);
    assert(mora_peer_offer_admit(&offer, 1000u, UINT64_C(3), true) == MORA_INNOVATION_OK);
    assert(mora_peer_offer_admit(&offer, 1000u, UINT64_C(3), false) == MORA_INNOVATION_POLICY_DENIED);
    assert(mora_peer_offer_admit(&offer, 5000u, UINT64_C(3), true) == MORA_INNOVATION_EXPIRED);

    mora_context_item context[2] = {0};
    (void)snprintf(context[0].app_id, sizeof(context[0].app_id), "files");
    (void)snprintf(context[0].title, sizeof(context[0].title), "Selected file metadata");
    context[0].metadata_bytes = 128u;
    (void)snprintf(context[1].app_id, sizeof(context[1].app_id), "notes");
    (void)snprintf(context[1].title, sizeof(context[1].title), "Current note metadata");
    context[1].metadata_bytes = 256u;
    assert(mora_context_validate(context, 2u) == MORA_INNOVATION_OK);
    context[1].metadata_bytes = MORA_INNOVATION_MAX_CONTEXT_BYTES;
    assert(mora_context_validate(context, 2u) == MORA_INNOVATION_LIMIT_EXCEEDED);
    assert(mora_sleep_transition_validate(MORA_SLEEP_AWAKE, MORA_SLEEP_QUIET, true) == MORA_INNOVATION_OK);
    assert(mora_sleep_transition_validate(MORA_SLEEP_AWAKE, MORA_SLEEP_QUIET, false) == MORA_INNOVATION_POLICY_DENIED);
    assert(mora_chameleon_profile_validate(MORA_CHAMELEON_PRESENTATION) == MORA_INNOVATION_OK);
    assert(mora_chameleon_profile_validate((mora_chameleon_profile)99) == MORA_INNOVATION_INVALID_ARGUMENT);

    puts("MORA_INNOVATION_CORE:PASS");
    return 0;
}
