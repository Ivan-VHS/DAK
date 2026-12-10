#ifndef DAK_PCI_CONFIG_H
#define DAK_PCI_CONFIG_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define DAK_PCI_MAX_BARS 6u
#define DAK_PCI_MAX_CAPABILITIES 48u
typedef enum dak_pci_status {
    DAK_PCI_OK = 0, DAK_PCI_INVALID_ARGUMENT,
    DAK_PCI_TOO_SHORT, DAK_PCI_NO_DEVICE,
    DAK_PCI_UNSUPPORTED_HEADER, DAK_PCI_INVALID_BAR,
    DAK_PCI_INVALID_CAPABILITY_LIST, DAK_PCI_CAPABILITY_CYCLE,
    DAK_PCI_LIMIT
} dak_pci_status;
typedef struct dak_pci_bar {
    uint64_t address;
    uint8_t present;
    uint8_t is_io;
    uint8_t is_64_bit;
    uint8_t prefetchable;
} dak_pci_bar;
typedef struct dak_pci_device {
    uint16_t vendor_id, device_id;
    uint16_t command, status;
    uint16_t subsystem_vendor_id, subsystem_id;
    uint8_t revision_id, programming_interface, subclass, class_code;
    uint8_t header_type, multifunction;
    dak_pci_bar bars[DAK_PCI_MAX_BARS];
    uint8_t capability_ids[DAK_PCI_MAX_CAPABILITIES];
    uint8_t capability_offsets[DAK_PCI_MAX_CAPABILITIES];
    size_t capability_count;
} dak_pci_device;
/* Parses a caller-supplied 256-byte PCI config snapshot. No config-space
 * write, BAR sizing probe, port I/O or MMIO is performed. */
dak_pci_status dak_pci_snapshot_parse(
    const void *config, size_t config_bytes,
    dak_pci_device *device, size_t *error_offset);
const char *dak_pci_status_name(dak_pci_status status);
#ifdef __cplusplus
}
#endif
#endif
