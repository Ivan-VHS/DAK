#include "chrono_synapse.h"

#include <stddef.h>
#include <stdint.h>

#define CHRONO_SYNAPSE_EMA_ALPHA_Q15 UINT32_C(4588)
#define CHRONO_SYNAPSE_FNV_OFFSET UINT32_C(2166136261)
#define CHRONO_SYNAPSE_FNV_PRIME UINT32_C(16777619)
#define CHRONO_SYNAPSE_U32_MODULUS UINT64_C(4294967296)
#define CHRONO_SYNAPSE_CADENCE_MAX_MILLIHZ UINT32_C(240000)

static int64_t floor_divide_q15(int64_t value)
{
    int64_t quotient = value / (int64_t)CHRONO_SYNAPSE_Q15_ONE;
    const int64_t remainder = value % (int64_t)CHRONO_SYNAPSE_Q15_ONE;
    if (remainder < 0) --quotient;
    return quotient;
}

static uint16_t ema_q15(uint16_t previous, uint16_t sample)
{
    const int64_t delta = (int64_t)sample - (int64_t)previous;
    const int64_t scaled = delta * (int64_t)CHRONO_SYNAPSE_EMA_ALPHA_Q15;
    const int64_t next = (int64_t)previous + floor_divide_q15(scaled);
    if (next <= 0) return 0u;
    if (next >= (int64_t)CHRONO_SYNAPSE_Q15_ONE) return CHRONO_SYNAPSE_Q15_ONE;
    return (uint16_t)next;
}

static uint16_t inverse_smoothstep_q15(uint16_t drift_q15)
{
    const uint64_t x = (uint64_t)CHRONO_SYNAPSE_Q15_ONE - (uint64_t)drift_q15;
    const uint64_t lower = UINT64_C(5) * (uint64_t)CHRONO_SYNAPSE_Q15_ONE;
    const uint64_t upper = UINT64_C(95) * (uint64_t)CHRONO_SYNAPSE_Q15_ONE;
    uint64_t t;
    uint64_t numerator;

    if (x * UINT64_C(100) <= lower) return 0u;
    if (x * UINT64_C(100) >= upper) return CHRONO_SYNAPSE_Q15_ONE;

    /* t = (x - 0.05) / 0.90, represented in Q15 with floor semantics. */
    t = (x * UINT64_C(100) - lower) / UINT64_C(90);
    numerator = t * t *
        (UINT64_C(3) * (uint64_t)CHRONO_SYNAPSE_Q15_ONE - UINT64_C(2) * t);
    return (uint16_t)(numerator /
        ((uint64_t)CHRONO_SYNAPSE_Q15_ONE * (uint64_t)CHRONO_SYNAPSE_Q15_ONE));
}

static uint32_t fnv1a_fold_byte(uint32_t hash, uint8_t value)
{
    return (hash ^ (uint32_t)value) * CHRONO_SYNAPSE_FNV_PRIME;
}

static uint32_t hash_node(uint64_t period_us, uint8_t device_mask)
{
    uint32_t hash = fnv1a_fold_byte(CHRONO_SYNAPSE_FNV_OFFSET, device_mask);
    unsigned int index;
    for (index = 0u; index < 8u; ++index) {
        const uint8_t byte = (uint8_t)((period_us >> (index * 8u)) & UINT64_C(0xFF));
        hash = fnv1a_fold_byte(hash, byte);
    }
    return hash;
}

static uint32_t hash_cluster(uint64_t period_us, uint8_t device_mask)
{
    uint32_t hash = CHRONO_SYNAPSE_FNV_OFFSET;
    unsigned int index;
    for (index = 0u; index < 8u; ++index) {
        const uint8_t byte = (uint8_t)((period_us >> (index * 8u)) & UINT64_C(0xFF));
        hash = fnv1a_fold_byte(hash, byte);
    }
    return fnv1a_fold_byte(hash, device_mask);
}

static uint32_t swing_offset_us(uint32_t cadence_millihz)
{
    const uint64_t scaled = (uint64_t)cadence_millihz * UINT64_C(618034);
    const uint64_t fraction_ppm = (scaled / UINT64_C(1000)) % UINT64_C(1000000);
    return (uint32_t)((fraction_ppm * (uint64_t)CHRONO_SYNAPSE_SWING_MAX_US) /
                      UINT64_C(1000000));
}

chrono_synapse_status chrono_synapse_validate_packet_v1(
    const chrono_synapse_packet_v1 *packet)
{
    if (packet == NULL) return CHRONO_SYNAPSE_INVALID_ARGUMENT;
    if (packet->timestamp_us == 0u || packet->timestamp_us > INT64_MAX ||
        packet->cadence_millihz > CHRONO_SYNAPSE_CADENCE_MAX_MILLIHZ ||
        packet->entropy_q15 > CHRONO_SYNAPSE_Q15_ONE ||
        (packet->device_mask != 1u && packet->device_mask != 2u)) {
        return CHRONO_SYNAPSE_INVALID_ARGUMENT;
    }
    return CHRONO_SYNAPSE_OK;
}

chrono_synapse_status chrono_synapse_state_init_v1(
    chrono_synapse_state_v1 *state,
    uint64_t previous_timestamp_us,
    uint16_t previous_entropy_q15)
{
    chrono_synapse_state_v1 next;
    if (state == NULL || previous_timestamp_us == 0u ||
        previous_timestamp_us > INT64_MAX ||
        previous_entropy_q15 > CHRONO_SYNAPSE_Q15_ONE) {
        return CHRONO_SYNAPSE_INVALID_ARGUMENT;
    }
    next.previous_timestamp_us = previous_timestamp_us;
    next.entropy_ema_q15 = previous_entropy_q15;
    next.initialized = 1u;
    *state = next;
    return CHRONO_SYNAPSE_OK;
}

chrono_synapse_status chrono_synapse_derive_node_v1(
    chrono_synapse_state_v1 *state,
    const chrono_synapse_packet_v1 *packet,
    chrono_synapse_node_v1 *out_node)
{
    chrono_synapse_node_v1 next_node;
    uint64_t period_us;
    uint16_t next_entropy;

    if (state == NULL || packet == NULL || out_node == NULL) {
        return CHRONO_SYNAPSE_INVALID_ARGUMENT;
    }
    if (state->initialized != 1u) return CHRONO_SYNAPSE_NOT_INITIALIZED;
    if (state->previous_timestamp_us == 0u ||
        state->previous_timestamp_us > INT64_MAX ||
        state->entropy_ema_q15 > CHRONO_SYNAPSE_Q15_ONE) {
        return CHRONO_SYNAPSE_INVALID_ARGUMENT;
    }
    if (chrono_synapse_validate_packet_v1(packet) != CHRONO_SYNAPSE_OK ||
        packet->timestamp_us <= state->previous_timestamp_us) {
        return CHRONO_SYNAPSE_INVALID_ARGUMENT;
    }
    period_us = packet->timestamp_us - state->previous_timestamp_us;
    if (period_us < CHRONO_SYNAPSE_PERIOD_MIN_US ||
        period_us > CHRONO_SYNAPSE_PERIOD_MAX_US) {
        return CHRONO_SYNAPSE_PERIOD_OUT_OF_RANGE;
    }

    next_entropy = ema_q15(state->entropy_ema_q15, packet->entropy_q15);
    next_node.node_id = hash_node(period_us, packet->device_mask);
    next_node.weight_q15 = inverse_smoothstep_q15(next_entropy);
    next_node.swing_offset_us = swing_offset_us(packet->cadence_millihz);
    next_node.cluster_hash = hash_cluster(period_us, packet->device_mask);

    state->previous_timestamp_us = packet->timestamp_us;
    state->entropy_ema_q15 = next_entropy;
    *out_node = next_node;
    return CHRONO_SYNAPSE_OK;
}

chrono_synapse_status chrono_synapse_fuse_nodes_v1(
    const chrono_synapse_node_v1 *desktop,
    const chrono_synapse_node_v1 *mobile,
    chrono_synapse_fusion_v1 *out_fusion)
{
    chrono_synapse_fusion_v1 next;
    const int64_t phase_delta = desktop != NULL && mobile != NULL
        ? (int64_t)desktop->swing_offset_us - (int64_t)mobile->swing_offset_us : 0;
    uint64_t fused_weight;

    if (desktop == NULL || mobile == NULL || out_fusion == NULL) {
        return CHRONO_SYNAPSE_INVALID_ARGUMENT;
    }
    if (desktop->weight_q15 > CHRONO_SYNAPSE_Q15_ONE ||
        mobile->weight_q15 > CHRONO_SYNAPSE_Q15_ONE ||
        desktop->swing_offset_us > CHRONO_SYNAPSE_SWING_MAX_US ||
        mobile->swing_offset_us > CHRONO_SYNAPSE_SWING_MAX_US) {
        return CHRONO_SYNAPSE_INVALID_ARGUMENT;
    }

    fused_weight =
        ((uint64_t)desktop->weight_q15 * UINT64_C(21299) +
         (uint64_t)mobile->weight_q15 * UINT64_C(11469)) /
        (uint64_t)CHRONO_SYNAPSE_Q15_ONE;
    next.phase_locked =
        (phase_delta > -(int64_t)CHRONO_SYNAPSE_PHASE_LOCK_TOLERANCE_US &&
         phase_delta < (int64_t)CHRONO_SYNAPSE_PHASE_LOCK_TOLERANCE_US) ? 1u : 0u;
    if (next.phase_locked != 0u) fused_weight = (fused_weight * UINT64_C(5)) / UINT64_C(4);
    if (fused_weight > CHRONO_SYNAPSE_Q15_ONE) {
        fused_weight = CHRONO_SYNAPSE_Q15_ONE;
    }

    next.node.node_id = desktop->node_id ^ mobile->node_id;
    next.node.weight_q15 = (uint16_t)fused_weight;
    next.node.swing_offset_us =
        (desktop->swing_offset_us + mobile->swing_offset_us) / 2u;
    next.node.cluster_hash = desktop->cluster_hash | mobile->cluster_hash;

    *out_fusion = next;
    return CHRONO_SYNAPSE_OK;
}
