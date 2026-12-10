#ifdef NDEBUG
#undef NDEBUG
#endif

#include "device_registry.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static duck_device_record make_device(const char *id, const char *parent,
                                      unsigned removable, unsigned critical)
{
    duck_device_record record;
    memset(&record, 0, sizeof(record));
    (void)snprintf(record.instance_id, sizeof(record.instance_id), "%s", id);
    (void)snprintf(record.friendly_name, sizeof(record.friendly_name), "%s", "Duck test device");
    (void)snprintf(record.hardware_id, sizeof(record.hardware_id), "%s", "PCI\\VEN_1234&DEV_5678");
    (void)snprintf(record.parent_id, sizeof(record.parent_id), "%s", parent);
    record.bus = DUCK_DEVICE_BUS_PCI;
    record.state = DUCK_DEVICE_DISCOVERED;
    record.removable = (uint8_t)removable;
    record.critical = (uint8_t)critical;
    return record;
}

int main(void)
{
    duck_device_registry registry;
    duck_device_record root = make_device("pci-root", "", 0u, 1u);
    duck_device_record child = make_device("pci-child", "pci-root", 1u, 0u);
    duck_device_event events[16];
    const duck_device_record *found;
    size_t count;

    duck_device_registry_init(&registry);
    assert(registry.revision == 0u);
    assert(duck_device_registry_add(&registry, &root, 0u) == DUCK_DEVICE_OK);
    assert(registry.revision == 1u);
    assert(duck_device_registry_add(&registry, &root, 1u) == DUCK_DEVICE_DUPLICATE_ID);
    assert(duck_device_registry_add(&registry, &child, 1u) == DUCK_DEVICE_OK);
    assert(duck_device_registry_add(&registry, &child, 0u)
           == DUCK_DEVICE_STALE_REVISION);

    found = duck_device_registry_find(&registry, "pci-root");
    assert(found != NULL);
    assert(found->critical == 1u);
    assert(found->generation == 1u);

    assert(duck_device_registry_transition(&registry, "pci-root",
        DUCK_DEVICE_ENUMERATED, 2u) == DUCK_DEVICE_OK);
    assert(duck_device_registry_transition(&registry, "pci-root",
        DUCK_DEVICE_BOUND, 3u) == DUCK_DEVICE_OK);
    assert(duck_device_registry_transition(&registry, "pci-root",
        DUCK_DEVICE_DISCOVERED, 4u) == DUCK_DEVICE_INVALID_TRANSITION);
    assert(duck_device_registry_transition(&registry, "missing",
        DUCK_DEVICE_BOUND, 4u) == DUCK_DEVICE_NOT_FOUND);

    assert(duck_device_registry_remove(&registry, "pci-root", registry.revision)
           == DUCK_DEVICE_PARENT_CYCLE);
    assert(duck_device_registry_remove(&registry, "pci-child", registry.revision)
           == DUCK_DEVICE_OK);
    assert(duck_device_registry_remove(&registry, "pci-child", registry.revision)
           == DUCK_DEVICE_INVALID_TRANSITION);
    assert(duck_device_registry_remove(&registry, "pci-root", registry.revision)
           == DUCK_DEVICE_INVALID_RECORD);

    count = duck_device_registry_events(&registry, events, 16u);
    assert(count == 5u);
    assert(events[count - 1u].next_state == DUCK_DEVICE_REMOVED);
    assert(events[0].sequence == 1u);
    assert(duck_device_registry_events(&registry, events, 0u) == 0u);

    root = make_device("bad", "bad", 0u, 0u);
    assert(duck_device_record_validate(&root) == DUCK_DEVICE_PARENT_CYCLE);
    root = make_device("bad", "", 0u, 0u);
    root.reserved[2] = 1u;
    assert(duck_device_record_validate(&root) == DUCK_DEVICE_INVALID_RECORD);
    assert(strcmp(duck_device_result_name(DUCK_DEVICE_STALE_REVISION),
                  "stale_revision") == 0);
    puts("Duck device registry tests passed.");
    return 0;
}
