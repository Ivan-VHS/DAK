#include "resource_policy.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>

static uint8_t next_state(uint16_t usage, uint8_t current)
{
    uint8_t next = UINT8_MAX;
    assert(dak_ro_memory_pressure_next(usage, current, 700U, 900U, 650U, 850U, &next) == 0);
    return next;
}

int main(void)
{
    uint8_t next = UINT8_MAX;
    assert(next_state(699U, DAK_RO_MEMORY_NORMAL) == DAK_RO_MEMORY_NORMAL);
    assert(next_state(700U, DAK_RO_MEMORY_NORMAL) == DAK_RO_MEMORY_WARNING);
    assert(next_state(670U, DAK_RO_MEMORY_WARNING) == DAK_RO_MEMORY_WARNING);
    assert(next_state(650U, DAK_RO_MEMORY_WARNING) == DAK_RO_MEMORY_NORMAL);
    assert(next_state(900U, DAK_RO_MEMORY_NORMAL) == DAK_RO_MEMORY_CRITICAL);
    assert(next_state(850U, DAK_RO_MEMORY_CRITICAL) == DAK_RO_MEMORY_WARNING);
    assert(next_state(650U, DAK_RO_MEMORY_CRITICAL) == DAK_RO_MEMORY_NORMAL);
    assert(dak_ro_memory_pressure_next(1001U, 0U, 700U, 900U, 650U, 850U, &next) == -1);
    assert(dak_ro_memory_pressure_next(500U, 3U, 700U, 900U, 650U, 850U, &next) == -1);
    assert(dak_ro_memory_pressure_next(500U, 0U, 900U, 700U, 650U, 850U, &next) == -1);
    assert(dak_ro_memory_pressure_next(500U, 0U, 700U, 900U, 650U, 850U, NULL) == -1);
    assert(dak_ro_worker_load_permille(0U, 8U, 0U) == 0U);
    assert(dak_ro_worker_load_permille(4U, 8U, 0U) == 375U);
    assert(dak_ro_worker_load_permille(4U, 8U, 1000U) == 625U);
    assert(dak_ro_worker_load_permille(12U, 8U, 1000U) == 1000U);
    assert(dak_ro_worker_load_permille(1U, 0U, 100U) == UINT32_MAX);
    assert(dak_ro_worker_load_permille(1U, 8U, 1001U) == UINT32_MAX);
    puts("resource-policy contracts: PASS");
    return 0;
}
