#include "duck_apic.h"

#define APIC_REG_ID UINT32_C(0x020)
#define APIC_REG_EOI UINT32_C(0x0b0)
#define APIC_REG_ICR_LOW UINT32_C(0x300)
#define APIC_REG_ICR_HIGH UINT32_C(0x310)
#define APIC_REG_LVT_TIMER UINT32_C(0x320)
#define APIC_REG_TIMER_INITIAL UINT32_C(0x380)
#define APIC_REG_TIMER_DIVIDE UINT32_C(0x3e0)
#define APIC_ICR_DELIVERY_PENDING UINT32_C(0x00001000)
#define APIC_LVT_PERIODIC UINT32_C(0x00020000)

duck_apic_status duck_apic_attach(duck_local_apic *apic, const duck_apic_ops *ops)
{
    uint32_t id;
    if (apic == NULL || ops == NULL || ops->read32 == NULL || ops->write32 == NULL)
        return DUCK_APIC_INVALID_ARGUMENT;
    if (!ops->read32(ops->context, APIC_REG_ID, &id)) return DUCK_APIC_PROVIDER_ERROR;
    apic->ops = *ops;
    apic->apic_id = id >> 24u;
    apic->initialized = 1u;
    return DUCK_APIC_OK;
}

duck_apic_status duck_apic_eoi(duck_local_apic *apic)
{
    if (apic == NULL || apic->initialized == 0u) return DUCK_APIC_INVALID_ARGUMENT;
    return apic->ops.write32(apic->ops.context, APIC_REG_EOI, 0u)
        ? DUCK_APIC_OK : DUCK_APIC_PROVIDER_ERROR;
}

duck_apic_status duck_apic_timer_configure(
    duck_local_apic *apic, uint8_t vector, uint32_t initial_count,
    uint8_t divide_value, int periodic
)
{
    uint32_t lvt;
    if (apic == NULL || apic->initialized == 0u || vector < 0x20u ||
        initial_count == 0u || (periodic != 0 && periodic != 1) ||
        (divide_value != 0u && divide_value != 1u && divide_value != 2u &&
         divide_value != 3u && divide_value != 8u && divide_value != 9u &&
         divide_value != 10u && divide_value != 11u)) return DUCK_APIC_INVALID_ARGUMENT;
    lvt = (uint32_t)vector | (periodic != 0 ? APIC_LVT_PERIODIC : 0u);
    if (!apic->ops.write32(apic->ops.context, APIC_REG_TIMER_DIVIDE, (uint32_t)divide_value) ||
        !apic->ops.write32(apic->ops.context, APIC_REG_LVT_TIMER, lvt) ||
        !apic->ops.write32(apic->ops.context, APIC_REG_TIMER_INITIAL, initial_count))
        return DUCK_APIC_PROVIDER_ERROR;
    return DUCK_APIC_OK;
}

duck_apic_status duck_apic_send_ipi(
    duck_local_apic *apic, uint32_t destination_apic_id,
    uint8_t vector, uint32_t poll_limit
)
{
    uint32_t status;
    uint32_t attempt;
    if (apic == NULL || apic->initialized == 0u || destination_apic_id > 0xffu ||
        vector < 0x10u || poll_limit == 0u)
        return DUCK_APIC_INVALID_ARGUMENT;
    for (attempt = 0u; attempt < poll_limit; ++attempt) {
        if (!apic->ops.read32(apic->ops.context, APIC_REG_ICR_LOW, &status))
            return DUCK_APIC_PROVIDER_ERROR;
        if ((status & APIC_ICR_DELIVERY_PENDING) == 0u) break;
    }
    if (attempt == poll_limit) return DUCK_APIC_PROVIDER_ERROR;
    if (!apic->ops.write32(apic->ops.context, APIC_REG_ICR_HIGH, destination_apic_id << 24u) ||
        !apic->ops.write32(apic->ops.context, APIC_REG_ICR_LOW, (uint32_t)vector))
        return DUCK_APIC_PROVIDER_ERROR;
    for (attempt = 0u; attempt < poll_limit; ++attempt) {
        if (!apic->ops.read32(apic->ops.context, APIC_REG_ICR_LOW, &status))
            return DUCK_APIC_PROVIDER_ERROR;
        if ((status & APIC_ICR_DELIVERY_PENDING) == 0u) return DUCK_APIC_OK;
    }
    return DUCK_APIC_PROVIDER_ERROR;
}
