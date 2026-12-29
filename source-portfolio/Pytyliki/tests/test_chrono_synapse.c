#include "chrono_synapse.h"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdint.h>
#include <stdio.h>

static void test_packet_validation(void)
{
    const chrono_synapse_packet_v1 valid = {
        UINT64_C(2500000), UINT32_C(93000), UINT16_C(8192), UINT8_C(1)
    };
    chrono_synapse_packet_v1 invalid = valid;

    assert(chrono_synapse_validate_packet_v1(&valid) == CHRONO_SYNAPSE_OK);
    invalid.device_mask = 3u;
    assert(chrono_synapse_validate_packet_v1(&invalid) == CHRONO_SYNAPSE_INVALID_ARGUMENT);
    invalid = valid;
    invalid.entropy_q15 = 32769u;
    assert(chrono_synapse_validate_packet_v1(&invalid) == CHRONO_SYNAPSE_INVALID_ARGUMENT);
    invalid = valid;
    invalid.cadence_millihz = 240001u;
    assert(chrono_synapse_validate_packet_v1(&invalid) == CHRONO_SYNAPSE_INVALID_ARGUMENT);
    assert(chrono_synapse_validate_packet_v1(NULL) == CHRONO_SYNAPSE_INVALID_ARGUMENT);
}

static void test_node_derivation(void)
{
    chrono_synapse_state_v1 state;
    chrono_synapse_packet_v1 packet = {
        UINT64_C(2500000), UINT32_C(93000), UINT16_C(8192), UINT8_C(1)
    };
    chrono_synapse_node_v1 node = {0u, 0u, 0u, 0u};
    const uint64_t expected_scaled = UINT64_C(93000) * UINT64_C(618034);
    const uint64_t expected_fraction = (expected_scaled / UINT64_C(1000)) % UINT64_C(1000000);
    const uint32_t expected_swing = (uint32_t)(
        expected_fraction * (uint64_t)CHRONO_SYNAPSE_SWING_MAX_US / UINT64_C(1000000));

    assert(chrono_synapse_state_init_v1(&state, UINT64_C(2000000), UINT16_C(8192))
           == CHRONO_SYNAPSE_OK);
    assert(chrono_synapse_derive_node_v1(&state, &packet, &node) == CHRONO_SYNAPSE_OK);
    assert(state.previous_timestamp_us == packet.timestamp_us);
    assert(node.weight_q15 <= CHRONO_SYNAPSE_Q15_ONE);
    assert(node.swing_offset_us == expected_swing);
    assert(node.swing_offset_us <= CHRONO_SYNAPSE_SWING_MAX_US);
    /* Canonical vector shared with the Reaper reference contract. */
    assert(node.node_id == UINT32_C(29449272));
    assert(node.weight_q15 == UINT16_C(28632));
    assert(node.swing_offset_us == UINT32_C(5964));
    assert(node.cluster_hash == UINT32_C(891290364));

    {
        const chrono_synapse_state_v1 before = state;
        const chrono_synapse_node_v1 output_before = node;
        packet.timestamp_us += UINT64_C(500);
        assert(chrono_synapse_derive_node_v1(&state, &packet, &node)
               == CHRONO_SYNAPSE_PERIOD_OUT_OF_RANGE);
        assert(state.previous_timestamp_us == before.previous_timestamp_us);
        assert(state.entropy_ema_q15 == before.entropy_ema_q15);
        assert(node.node_id == output_before.node_id);
    }

    packet.timestamp_us = state.previous_timestamp_us + UINT64_C(2000001);
    assert(chrono_synapse_derive_node_v1(&state, &packet, &node)
           == CHRONO_SYNAPSE_PERIOD_OUT_OF_RANGE);

    packet.timestamp_us = state.previous_timestamp_us + UINT64_C(1000);
    packet.device_mask = 3u;
    assert(chrono_synapse_derive_node_v1(&state, &packet, &node)
           == CHRONO_SYNAPSE_INVALID_ARGUMENT);
}

static void test_weight_saturation(void)
{
    chrono_synapse_state_v1 state;
    chrono_synapse_packet_v1 packet = {
        UINT64_C(2001000), UINT32_C(0), UINT16_C(0), UINT8_C(1)
    };
    chrono_synapse_node_v1 node = {0u, 0u, 0u, 0u};

    assert(chrono_synapse_state_init_v1(&state, UINT64_C(2000000), 0u)
           == CHRONO_SYNAPSE_OK);
    assert(chrono_synapse_derive_node_v1(&state, &packet, &node) == CHRONO_SYNAPSE_OK);
    assert(node.weight_q15 == CHRONO_SYNAPSE_Q15_ONE);

    packet.timestamp_us += UINT64_C(1000);
    packet.entropy_q15 = CHRONO_SYNAPSE_Q15_ONE;
    assert(chrono_synapse_state_init_v1(&state, packet.timestamp_us - UINT64_C(1000),
                                        CHRONO_SYNAPSE_Q15_ONE) == CHRONO_SYNAPSE_OK);
    assert(chrono_synapse_derive_node_v1(&state, &packet, &node) == CHRONO_SYNAPSE_OK);
    assert(node.weight_q15 == 0u);
}

static void test_fusion(void)
{
    const chrono_synapse_node_v1 desktop = {
        UINT32_C(0x00000F0F), CHRONO_SYNAPSE_Q15_ONE, UINT32_C(6000), UINT32_C(0x0000000F)
    };
    const chrono_synapse_node_v1 mobile = {
        UINT32_C(0x0000F0F0), UINT16_C(16384), UINT32_C(7000), UINT32_C(0x000000F0)
    };
    chrono_synapse_fusion_v1 fusion = {0};

    assert(chrono_synapse_fuse_nodes_v1(&desktop, &mobile, &fusion) == CHRONO_SYNAPSE_OK);
    assert(fusion.phase_locked == 1u);
    assert(fusion.node.node_id == (desktop.node_id ^ mobile.node_id));
    assert(fusion.node.cluster_hash == (desktop.cluster_hash | mobile.cluster_hash));
    assert(fusion.node.swing_offset_us == 6500u);
    assert(fusion.node.weight_q15 <= CHRONO_SYNAPSE_Q15_ONE);

    {
        chrono_synapse_node_v1 boundary = mobile;
        boundary.swing_offset_us = 7800u;
        assert(chrono_synapse_fuse_nodes_v1(&desktop, &boundary, &fusion) == CHRONO_SYNAPSE_OK);
        assert(fusion.phase_locked == 0u);
    }

    {
        chrono_synapse_node_v1 invalid = desktop;
        invalid.weight_q15 = 32769u;
        assert(chrono_synapse_fuse_nodes_v1(&invalid, &mobile, &fusion)
               == CHRONO_SYNAPSE_INVALID_ARGUMENT);
    }
}

int main(void)
{
    chrono_synapse_state_v1 state;
    assert(chrono_synapse_state_init_v1(&state, 1u, 0u) == CHRONO_SYNAPSE_OK);
    assert(chrono_synapse_state_init_v1(NULL, 1u, 0u) == CHRONO_SYNAPSE_INVALID_ARGUMENT);
    test_packet_validation();
    test_node_derivation();
    test_weight_saturation();
    test_fusion();
    puts("CHRONO_SYNAPSE_C17:PASS");
    return 0;
}
