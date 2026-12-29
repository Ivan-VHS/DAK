#ifndef PYTYLIKI_CHRONO_SYNAPSE_H
#define PYTYLIKI_CHRONO_SYNAPSE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define CHRONO_SYNAPSE_ABI_VERSION 1u
#define CHRONO_SYNAPSE_Q15_ONE UINT16_C(32768)
#define CHRONO_SYNAPSE_PERIOD_MIN_US UINT64_C(1000)
#define CHRONO_SYNAPSE_PERIOD_MAX_US UINT64_C(2000000)
#define CHRONO_SYNAPSE_SWING_MAX_US UINT32_C(12500)
#define CHRONO_SYNAPSE_PHASE_LOCK_TOLERANCE_US UINT32_C(1800)

typedef enum {
    CHRONO_SYNAPSE_OK = 0,
    CHRONO_SYNAPSE_INVALID_ARGUMENT = 1,
    CHRONO_SYNAPSE_NOT_INITIALIZED = 2,
    CHRONO_SYNAPSE_PERIOD_OUT_OF_RANGE = 3
} chrono_synapse_status;

typedef struct {
    uint64_t timestamp_us;
    uint32_t cadence_millihz;
    uint16_t entropy_q15;
    uint8_t device_mask;
} chrono_synapse_packet_v1;

typedef struct {
    uint32_t node_id;
    uint16_t weight_q15;
    uint32_t swing_offset_us;
    uint32_t cluster_hash;
} chrono_synapse_node_v1;

typedef struct {
    chrono_synapse_node_v1 node;
    uint8_t phase_locked;
} chrono_synapse_fusion_v1;

typedef struct {
    uint64_t previous_timestamp_us;
    uint16_t entropy_ema_q15;
    uint8_t initialized;
} chrono_synapse_state_v1;

/* Pure bounded operations. No allocation, I/O, clocks, sensors, locks or globals. */
chrono_synapse_status chrono_synapse_validate_packet_v1(
    const chrono_synapse_packet_v1 *packet);

chrono_synapse_status chrono_synapse_state_init_v1(
    chrono_synapse_state_v1 *state,
    uint64_t previous_timestamp_us,
    uint16_t previous_entropy_q15);

chrono_synapse_status chrono_synapse_derive_node_v1(
    chrono_synapse_state_v1 *state,
    const chrono_synapse_packet_v1 *packet,
    chrono_synapse_node_v1 *out_node);

chrono_synapse_status chrono_synapse_fuse_nodes_v1(
    const chrono_synapse_node_v1 *desktop,
    const chrono_synapse_node_v1 *mobile,
    chrono_synapse_fusion_v1 *out_fusion);

#ifdef __cplusplus
}
#endif

#endif
