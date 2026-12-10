#include "pci_config.h"
#include <string.h>
static uint16_t read16(const uint8_t *p) {
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8u));
}
static uint32_t read32(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8u) |
           ((uint32_t)p[2] << 16u) | ((uint32_t)p[3] << 24u);
}
static dak_pci_status fail(size_t *offset, dak_pci_status status, size_t at) {
    if (offset != NULL) *offset = at;
    return status;
}
dak_pci_status dak_pci_snapshot_parse(
    const void *config, size_t config_bytes,
    dak_pci_device *device, size_t *error_offset) {
    const uint8_t *p = (const uint8_t *)config;
    uint8_t header_type;
    uint32_t bar_count;
    if (error_offset != NULL) *error_offset = 0u;
    if (device != NULL) memset(device, 0, sizeof(*device));
    if (config == NULL || device == NULL)
        return fail(error_offset, DAK_PCI_INVALID_ARGUMENT, 0u);
    if (config_bytes < 256u)
        return fail(error_offset, DAK_PCI_TOO_SHORT, config_bytes);
    device->vendor_id = read16(p);
    device->device_id = read16(p + 2u);
    if (device->vendor_id == 0xffffu || device->vendor_id == 0u)
        return fail(error_offset, DAK_PCI_NO_DEVICE, 0u);
    device->command = read16(p + 4u);
    device->status = read16(p + 6u);
    device->revision_id = p[8u];
    device->programming_interface = p[9u];
    device->subclass = p[10u];
    device->class_code = p[11u];
    header_type = p[14u];
    device->header_type = (uint8_t)(header_type & 0x7fu);
    device->multifunction = (uint8_t)((header_type >> 7u) & 1u);
    if (device->header_type == 0u) {
        bar_count = 6u;
        device->subsystem_vendor_id = read16(p + 0x2cu);
        device->subsystem_id = read16(p + 0x2eu);
    } else if (device->header_type == 1u) {
        bar_count = 2u;
    } else {
        return fail(error_offset, DAK_PCI_UNSUPPORTED_HEADER, 14u);
    }
    {
        uint32_t index = 0u;
        while (index < bar_count) {
            const size_t at = 0x10u + (size_t)index * 4u;
            const uint32_t raw = read32(p + at);
            dak_pci_bar *bar = &device->bars[index];
            if (raw == 0u || raw == UINT32_MAX) {
                ++index;
                continue;
            }
            bar->present = 1u;
            if ((raw & 1u) != 0u) {
                bar->is_io = 1u;
                bar->address = (uint64_t)(raw & ~UINT32_C(3));
                ++index;
                continue;
            }
            {
                const uint32_t memory_type = (raw >> 1u) & 3u;
                bar->prefetchable = (uint8_t)((raw >> 3u) & 1u);
                if (memory_type == 3u)
                    return fail(error_offset, DAK_PCI_INVALID_BAR, at);
                bar->address = (uint64_t)(raw & ~UINT32_C(15));
                if (memory_type == 2u) {
                    uint32_t high;
                    if (index + 1u >= bar_count)
                        return fail(error_offset, DAK_PCI_INVALID_BAR, at);
                    high = read32(p + at + 4u);
                    bar->address |= (uint64_t)high << 32u;
                    bar->is_64_bit = 1u;
                    device->bars[index + 1u].present = 0u;
                    index += 2u;
                } else {
                    ++index;
                }
            }
        }
    }
    if ((device->status & (1u << 4u)) != 0u) {
        uint8_t capability = p[0x34u];
        uint8_t visited[32] = {0u};
        while (capability != 0u) {
            const size_t slot = (size_t)capability >> 2u;
            if (capability < 0x40u || capability > 0xfcu ||
                (capability & 3u) != 0u)
                return fail(error_offset, DAK_PCI_INVALID_CAPABILITY_LIST, capability);
            if ((visited[slot >> 3u] & (uint8_t)(1u << (slot & 7u))) != 0u)
                return fail(error_offset, DAK_PCI_CAPABILITY_CYCLE, capability);
            visited[slot >> 3u] |= (uint8_t)(1u << (slot & 7u));
            if (device->capability_count >= DAK_PCI_MAX_CAPABILITIES)
                return fail(error_offset, DAK_PCI_LIMIT, capability);
            device->capability_ids[device->capability_count] = p[capability];
            device->capability_offsets[device->capability_count] = capability;
            ++device->capability_count;
            capability = p[(size_t)capability + 1u];
        }
    }
    return DAK_PCI_OK;
}
const char *dak_pci_status_name(dak_pci_status status) {
    switch (status) {
        case DAK_PCI_OK: return "ok";
        case DAK_PCI_INVALID_ARGUMENT: return "invalid argument";
        case DAK_PCI_TOO_SHORT: return "configuration snapshot too short";
        case DAK_PCI_NO_DEVICE: return "no PCI function";
        case DAK_PCI_UNSUPPORTED_HEADER: return "unsupported PCI header";
        case DAK_PCI_INVALID_BAR: return "invalid BAR";
        case DAK_PCI_INVALID_CAPABILITY_LIST: return "invalid capability list";
        case DAK_PCI_CAPABILITY_CYCLE: return "capability cycle";
        case DAK_PCI_LIMIT: return "capability limit";
        default: return "unknown PCI status";
    }
}
