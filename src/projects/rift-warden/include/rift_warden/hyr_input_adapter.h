#ifndef RIFT_WARDEN_HYR_INPUT_ADAPTER_H
#define RIFT_WARDEN_HYR_INPUT_ADAPTER_H

#include "rift_warden/fixed_duel.h"
#include "hyr/hyr_input.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum RwHyrInputStatus {
    RW_HYR_INPUT_OK = 0,
    RW_HYR_INPUT_INVALID,
    RW_HYR_INPUT_ENGINE_ERROR,
    RW_HYR_INPUT_NO_ACTION,
    RW_HYR_INPUT_DUEL_QUEUE_FULL
} RwHyrInputStatus;

enum {
    RW_HYR_ACTION_BIT_STRIKE = 0u,
    RW_HYR_ACTION_BIT_PARRY = 1u,
    RW_HYR_ACTION_BIT_SHIFT = 2u,
    RW_HYR_ACTION_BIT_COUNTER = 3u,
    RW_HYR_ACTION_BIT_SPACING_LEFT = 4u,
    RW_HYR_ACTION_BIT_SPACING_RIGHT = 5u,
    RW_HYR_ACTION_BIT_SPACING_FORWARD = 6u,
    RW_HYR_ACTION_BIT_SPACING_BACK = 7u
};

typedef struct RwHyrInputAdapter {
    HyrInputSystem input;
    uint64_t last_consumed_tick;
    uint8_t initialized;
    uint8_t reserved[7];
} RwHyrInputAdapter;

RwHyrInputStatus rw_hyr_input_adapter_init(RwHyrInputAdapter *adapter);
RwHyrInputStatus rw_hyr_input_adapter_connect(
    RwHyrInputAdapter *adapter, uint32_t device_index, uint32_t generation);
RwHyrInputStatus rw_hyr_input_adapter_bind(
    RwHyrInputAdapter *adapter, HyrInputBinding binding);
RwHyrInputStatus rw_hyr_input_adapter_submit(
    RwHyrInputAdapter *adapter, HyrInputEvent event);
RwHyrInputStatus rw_hyr_input_adapter_consume(
    RwHyrInputAdapter *adapter, uint64_t tick, RwState *duel);

#ifdef __cplusplus
}
#endif
#endif
