#ifndef DUCKOS_DEVICE_REGISTRY_H
#define DUCKOS_DEVICE_REGISTRY_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DUCK_DEVICE_MAX 128u
#define DUCK_DEVICE_ID_CAP 96u
#define DUCK_DEVICE_NAME_CAP 96u
#define DUCK_DEVICE_HARDWARE_ID_CAP 160u
#define DUCK_DEVICE_EVENT_MAX 256u

typedef enum duck_device_bus {
    DUCK_DEVICE_BUS_UNKNOWN = 0,
    DUCK_DEVICE_BUS_PCI,
    DUCK_DEVICE_BUS_USB,
    DUCK_DEVICE_BUS_ACPI,
    DUCK_DEVICE_BUS_VIRTIO,
    DUCK_DEVICE_BUS_PLATFORM
} duck_device_bus;

typedef enum duck_device_state {
    DUCK_DEVICE_DISCOVERED = 0,
    DUCK_DEVICE_ENUMERATED,
    DUCK_DEVICE_BOUND,
    DUCK_DEVICE_DEGRADED,
    DUCK_DEVICE_DISABLED,
    DUCK_DEVICE_REMOVED
} duck_device_state;

typedef enum duck_device_result {
    DUCK_DEVICE_OK = 0,
    DUCK_DEVICE_INVALID_ARGUMENT,
    DUCK_DEVICE_INVALID_RECORD,
    DUCK_DEVICE_DUPLICATE_ID,
    DUCK_DEVICE_NOT_FOUND,
    DUCK_DEVICE_CAPACITY,
    DUCK_DEVICE_INVALID_TRANSITION,
    DUCK_DEVICE_STALE_REVISION,
    DUCK_DEVICE_PARENT_MISSING,
    DUCK_DEVICE_PARENT_CYCLE
} duck_device_result;

typedef struct duck_device_record {
    char instance_id[DUCK_DEVICE_ID_CAP];
    char friendly_name[DUCK_DEVICE_NAME_CAP];
    char hardware_id[DUCK_DEVICE_HARDWARE_ID_CAP];
    char driver_id[DUCK_DEVICE_ID_CAP];
    char parent_id[DUCK_DEVICE_ID_CAP];
    uint64_t generation;
    uint64_t revision;
    duck_device_bus bus;
    duck_device_state state;
    uint8_t removable;
    uint8_t critical;
    uint16_t pci_vendor_id;
    uint16_t pci_device_id;
    uint8_t pci_class_code;
    uint8_t pci_subclass;
    uint8_t pci_programming_interface;
    uint8_t pci_header_type;
    uint8_t pci_interrupt_line;
    uint8_t pci_interrupt_pin;
    uint32_t pci_bars[6];
    uint64_t pci_bar_bases[6];
    uint64_t pci_bar_sizes[6];
    uint8_t pci_bar_types[6];
    uint8_t pci_bar_prefetchable[6];
    uint8_t pci_bar_assigned[6];
    uint8_t reserved[6];
} duck_device_record;

typedef struct duck_device_event {
    uint64_t sequence;
    uint64_t revision;
    char instance_id[DUCK_DEVICE_ID_CAP];
    duck_device_state previous_state;
    duck_device_state next_state;
    duck_device_result result;
} duck_device_event;

typedef struct duck_device_registry {
    duck_device_record devices[DUCK_DEVICE_MAX];
    duck_device_event events[DUCK_DEVICE_EVENT_MAX];
    size_t count;
    size_t event_count;
    size_t event_head;
    uint64_t revision;
    uint64_t next_generation;
    uint64_t next_event_sequence;
} duck_device_registry;

/* Initialize an empty registry. Safe to call on uninitialized storage. */
void duck_device_registry_init(duck_device_registry *registry);

/* Validate a complete record before it enters the registry. */
duck_device_result duck_device_record_validate(const duck_device_record *record);

/* Add a record. A non-empty parent_id must already identify a registered device. */
duck_device_result duck_device_registry_add(
    duck_device_registry *registry,
    const duck_device_record *record,
    uint64_t expected_revision
);

/* Change state using compare-and-swap revision semantics. */
duck_device_result duck_device_registry_transition(
    duck_device_registry *registry,
    const char *instance_id,
    duck_device_state next_state,
    uint64_t expected_revision
);

/* Remove only removable, non-critical leaf devices. */
duck_device_result duck_device_registry_remove(
    duck_device_registry *registry,
    const char *instance_id,
    uint64_t expected_revision
);

/* Read-only lookup. Returned pointer remains valid until the next mutation. */
const duck_device_record *duck_device_registry_find(
    const duck_device_registry *registry,
    const char *instance_id
);

/* Copy the newest events in chronological order, oldest first. */
size_t duck_device_registry_events(
    const duck_device_registry *registry,
    duck_device_event *output,
    size_t capacity
);

const char *duck_device_result_name(duck_device_result result);

#ifdef __cplusplus
}
#endif

#endif
