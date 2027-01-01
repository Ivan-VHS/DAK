#include "rift_warden/hyr_input_adapter.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    RwHyrInputAdapter adapter;
    RwState duel;
    RwConfig config = rw_default_config();
    HyrInputBinding binding;
    HyrInputEvent event;

    assert(rw_init(&duel, &config) == RW_OK);
    assert(rw_hyr_input_adapter_init(&adapter) == RW_HYR_INPUT_OK);
    assert(rw_hyr_input_adapter_connect(&adapter, 0u, 1u) == RW_HYR_INPUT_OK);

    memset(&binding, 0, sizeof(binding));
    binding.device_index = 0u;
    binding.control = 0u;
    binding.action_bit = RW_HYR_ACTION_BIT_STRIKE;
    binding.kind = HYR_INPUT_BIND_BUTTON;
    binding.threshold = 1u;
    assert(rw_hyr_input_adapter_bind(&adapter, binding) == RW_HYR_INPUT_OK);

    memset(&event, 0, sizeof(event));
    event.tick = 1u;
    event.sequence = 1u;
    event.device_index = 0u;
    event.device_generation = 1u;
    event.control = 0u;
    event.value = 1;
    event.kind = HYR_INPUT_EVENT_BUTTON;
    assert(rw_hyr_input_adapter_submit(&adapter, event) == RW_HYR_INPUT_OK);
    assert(rw_hyr_input_adapter_consume(&adapter, 1u, &duel) == RW_HYR_INPUT_OK);
    assert(duel.input_count == 1u);
    assert(duel.input_queue[0].action == RW_ACTION_STRIKE);
    assert(duel.input_queue[0].sequence == 1u);
    assert(rw_hyr_input_adapter_consume(&adapter, 1u, &duel) == RW_HYR_INPUT_INVALID);
    puts("RIFT WARDEN HopeYouRise input adapter tests: OK");
    return 0;
}
