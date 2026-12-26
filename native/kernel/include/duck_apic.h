#ifndef DUCK_APIC_H
#define DUCK_APIC_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef int (*duck_apic_read32_fn)(void *context, uint32_t offset, uint32_t *value);
typedef int (*duck_apic_write32_fn)(void *context, uint32_t offset, uint32_t value);

typedef struct duck_apic_ops {
    void *context;
    duck_apic_read32_fn read32;
    duck_apic_write32_fn write32;
} duck_apic_ops;

typedef enum duck_apic_status {
    DUCK_APIC_OK = 0,
    DUCK_APIC_INVALID_ARGUMENT = 1,
    DUCK_APIC_PROVIDER_ERROR = 2
} duck_apic_status;

typedef struct duck_local_apic {
    duck_apic_ops ops;
    uint32_t apic_id;
    uint8_t initialized;
} duck_local_apic;

duck_apic_status duck_apic_attach(duck_local_apic *apic, const duck_apic_ops *ops);
duck_apic_status duck_apic_eoi(duck_local_apic *apic);
duck_apic_status duck_apic_timer_configure(
    duck_local_apic *apic, uint8_t vector, uint32_t initial_count,
    uint8_t divide_value, int periodic
);
duck_apic_status duck_apic_send_ipi(
    duck_local_apic *apic, uint32_t destination_apic_id,
    uint8_t vector, uint32_t poll_limit
);

#ifdef __cplusplus
}
#endif

#endif
