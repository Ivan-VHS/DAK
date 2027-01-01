#include "rift_warden/hyr_input_adapter.h"

#include <string.h>

static int adapter_valid(const RwHyrInputAdapter *adapter)
{
    return adapter != NULL && adapter->initialized == 1u;
}

static uint32_t action_mask(uint8_t action_bit)
{
    return UINT32_C(1) << action_bit;
}

static RwShiftKind contextual_shift(const RwState *duel)
{
    if (duel->boss_attack_shape == RW_ATTACK_SHAPE_HIGH) return RW_SHIFT_SLIP;
    if (duel->boss_attack_shape == RW_ATTACK_SHAPE_SWEEP) return RW_SHIFT_PIVOT;
    if (duel->boss_attack_shape == RW_ATTACK_SHAPE_PROJECTILE ||
        duel->boss_attack_shape == RW_ATTACK_SHAPE_UNBLOCKABLE) return RW_SHIFT_RIFT;
    return RW_SHIFT_PIVOT;
}

RwHyrInputStatus rw_hyr_input_adapter_init(RwHyrInputAdapter *adapter)
{
    if (adapter == NULL) return RW_HYR_INPUT_INVALID;
    memset(adapter, 0, sizeof(*adapter));
    if (hyr_input_init(&adapter->input, HYR_SOCD_NEUTRAL) != HYR_INPUT_OK)
        return RW_HYR_INPUT_ENGINE_ERROR;
    adapter->initialized = 1u;
    return RW_HYR_INPUT_OK;
}

RwHyrInputStatus rw_hyr_input_adapter_connect(
    RwHyrInputAdapter *adapter, uint32_t device_index, uint32_t generation)
{
    if (!adapter_valid(adapter)) return RW_HYR_INPUT_INVALID;
    return hyr_input_device_connect(&adapter->input, device_index, generation) == HYR_INPUT_OK
        ? RW_HYR_INPUT_OK : RW_HYR_INPUT_ENGINE_ERROR;
}

RwHyrInputStatus rw_hyr_input_adapter_bind(
    RwHyrInputAdapter *adapter, HyrInputBinding binding)
{
    if (!adapter_valid(adapter) || binding.action_bit >= HYR_INPUT_MAX_ACTIONS)
        return RW_HYR_INPUT_INVALID;
    return hyr_input_bind(&adapter->input, binding) == HYR_INPUT_OK
        ? RW_HYR_INPUT_OK : RW_HYR_INPUT_ENGINE_ERROR;
}

RwHyrInputStatus rw_hyr_input_adapter_submit(
    RwHyrInputAdapter *adapter, HyrInputEvent event)
{
    if (!adapter_valid(adapter)) return RW_HYR_INPUT_INVALID;
    return hyr_input_submit(&adapter->input, event) == HYR_INPUT_OK
        ? RW_HYR_INPUT_OK : RW_HYR_INPUT_ENGINE_ERROR;
}

RwHyrInputStatus rw_hyr_input_adapter_consume(
    RwHyrInputAdapter *adapter, uint64_t tick, RwState *duel)
{
    HyrInputFrame frame;
    RwAction selected = RW_ACTION_NONE;
    RwShiftKind shift = RW_SHIFT_NONE;
    HyrInputStatus status;
    const uint32_t pressed_mask = UINT32_MAX;

    if (!adapter_valid(adapter) || duel == NULL ||
        (adapter->last_consumed_tick != 0u && tick <= adapter->last_consumed_tick))
        return RW_HYR_INPUT_INVALID;

    status = hyr_input_consume_tick(&adapter->input, tick, &frame);
    if (status != HYR_INPUT_OK) return RW_HYR_INPUT_ENGINE_ERROR;
    adapter->last_consumed_tick = tick;

    if ((frame.pressed & action_mask(RW_HYR_ACTION_BIT_COUNTER)) != 0u)
        selected = RW_ACTION_COUNTER;
    else if ((frame.pressed & action_mask(RW_HYR_ACTION_BIT_PARRY)) != 0u)
        selected = RW_ACTION_PARRY;
    else if ((frame.pressed & action_mask(RW_HYR_ACTION_BIT_SHIFT)) != 0u) {
        selected = RW_ACTION_SHIFT;
        shift = contextual_shift(duel);
    } else if ((frame.pressed & action_mask(RW_HYR_ACTION_BIT_STRIKE)) != 0u)
        selected = RW_ACTION_STRIKE;
    else if ((frame.pressed & action_mask(RW_HYR_ACTION_BIT_SPACING_LEFT)) != 0u)
        selected = RW_ACTION_SPACING_LEFT;
    else if ((frame.pressed & action_mask(RW_HYR_ACTION_BIT_SPACING_RIGHT)) != 0u)
        selected = RW_ACTION_SPACING_RIGHT;
    else if ((frame.pressed & action_mask(RW_HYR_ACTION_BIT_SPACING_FORWARD)) != 0u)
        selected = RW_ACTION_SPACING_FORWARD;
    else if ((frame.pressed & action_mask(RW_HYR_ACTION_BIT_SPACING_BACK)) != 0u)
        selected = RW_ACTION_SPACING_BACK;

    (void)pressed_mask;
    if (selected == RW_ACTION_NONE) return RW_HYR_INPUT_NO_ACTION;
    return rw_submit_action(duel, selected, shift) == RW_OK
        ? RW_HYR_INPUT_OK : RW_HYR_INPUT_DUEL_QUEUE_FULL;
}
