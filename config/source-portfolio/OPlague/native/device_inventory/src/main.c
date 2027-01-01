#include "oplage/device_inventory.h"

#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    size_t required = 0u;
    size_t index;
    char error[256];
    oplage_device_result result;
    oplage_device_record *records = NULL;

    result = oplage_device_inventory_read(NULL, 0u, &required,
                                          error, sizeof(error));
    if (result != OPLAGE_DEVICE_BUFFER_TOO_SMALL &&
        result != OPLAGE_DEVICE_OK) {
        fprintf(stderr, "Device inventory: %s (%s)\n",
                oplage_device_result_name(result), error);
        return 2;
    }
    if (required == 0u) {
        puts("No present Plug and Play devices were returned.");
        return 0;
    }
    if (required > OPLAGE_DEVICE_INVENTORY_MAX) {
        fputs("Device inventory exceeded the configured record limit.\n", stderr);
        return 2;
    }

    records = (oplage_device_record *)calloc(required, sizeof(*records));
    if (records == NULL) {
        fputs("Could not allocate the bounded device result buffer.\n", stderr);
        return 2;
    }

    result = oplage_device_inventory_read(records, required, &required,
                                          error, sizeof(error));
    if (result != OPLAGE_DEVICE_OK) {
        fprintf(stderr, "Device inventory: %s (%s)\n",
                oplage_device_result_name(result), error);
        free(records);
        return 2;
    }

    printf("Present devices: %zu (read-only inventory)\n\n", required);
    for (index = 0u; index < required; ++index) {
        printf("%s\n  Status: %s\n  Manufacturer: %s\n"
               "  Instance ID: %s\n  Hardware ID: %s\n\n",
               records[index].name,
               records[index].status,
               records[index].manufacturer,
               records[index].instance_id,
               records[index].hardware_id);
    }

    free(records);
    return 0;
}
