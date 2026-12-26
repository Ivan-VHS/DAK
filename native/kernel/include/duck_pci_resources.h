#ifndef DUCK_PCI_RESOURCES_H
#define DUCK_PCI_RESOURCES_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DUCK_PCI_RESOURCE_MAX_WINDOWS 32u
#define DUCK_PCI_RESOURCE_MAX_LEASES 256u

typedef enum duck_pci_resource_kind {
    DUCK_PCI_RESOURCE_IO = 1,
    DUCK_PCI_RESOURCE_MMIO32 = 2,
    DUCK_PCI_RESOURCE_MMIO64 = 3
} duck_pci_resource_kind;

typedef struct duck_pci_resource_window {
    uint64_t base;
    uint64_t length;
    uint64_t cursor;
    duck_pci_resource_kind kind;
} duck_pci_resource_window;

typedef struct duck_pci_resource_lease {
    uint64_t lease_id;
    uint64_t base;
    uint64_t length;
    uint32_t owner_id;
    uint16_t window_index;
    uint16_t active;
} duck_pci_resource_lease;

typedef struct duck_pci_resource_manager {
    uint32_t window_count;
    uint32_t lease_count;
    uint64_t next_lease_id;
    duck_pci_resource_window windows[DUCK_PCI_RESOURCE_MAX_WINDOWS];
    duck_pci_resource_lease leases[DUCK_PCI_RESOURCE_MAX_LEASES];
} duck_pci_resource_manager;

typedef enum duck_pci_resource_status {
    DUCK_PCI_RESOURCE_OK = 0,
    DUCK_PCI_RESOURCE_INVALID_ARGUMENT = 1,
    DUCK_PCI_RESOURCE_INVALID_WINDOW = 2,
    DUCK_PCI_RESOURCE_OVERLAP = 3,
    DUCK_PCI_RESOURCE_CAPACITY = 4,
    DUCK_PCI_RESOURCE_EXHAUSTED = 5,
    DUCK_PCI_RESOURCE_NOT_FOUND = 6
} duck_pci_resource_status;

void duck_pci_resource_manager_init(duck_pci_resource_manager *manager);
duck_pci_resource_status duck_pci_resource_add_window(
    duck_pci_resource_manager *manager,
    duck_pci_resource_kind kind,
    uint64_t base,
    uint64_t length
);
duck_pci_resource_status duck_pci_resource_allocate(
    duck_pci_resource_manager *manager,
    duck_pci_resource_kind kind,
    uint64_t length,
    uint64_t alignment,
    uint32_t owner_id,
    uint64_t *lease_id,
    uint64_t *base
);
duck_pci_resource_status duck_pci_resource_release(
    duck_pci_resource_manager *manager,
    uint64_t lease_id,
    uint32_t owner_id
);

#ifdef __cplusplus
}
#endif

#endif
