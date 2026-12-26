#ifndef DUCK_PCI_LEGACY_H
#define DUCK_PCI_LEGACY_H

#include "duck_pci.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * PCI Configuration Mechanism #1 adapter (CF8/CFC). Use only on a platform
 * that has explicitly qualified this legacy mechanism. The caller must ensure
 * single-owner access: do not call concurrently or from interrupt context.
 */
int duck_pci_legacy_read32(
    void *context,
    uint8_t bus,
    uint8_t device,
    uint8_t function,
    uint16_t offset,
    uint32_t *value
);

void duck_pci_legacy_configure(duck_pci_config_ops *ops);

#ifdef __cplusplus
}
#endif

#endif
