#include "ivh/function_access.h"
#include "oplage/device_inventory.h"
#include "oplage/authenticode.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int fa_project_action_available(const char *id)
{
    return id != NULL &&
        (strcmp(id, "pnp-inventory") == 0 ||
         strcmp(id, "authenticode-verify") == 0);
}

fa_action_result fa_project_action(const char *id, const char *request,
                                   char *output, size_t output_capacity)
{
    size_t count = 0u;
    size_t index;
    oplage_device_result result;
    oplage_device_record *records;
    char error_text[512];

    (void)request;
    if (id == NULL || output == NULL || output_capacity == 0u) {
        return FA_ACTION_INVALID_ARGUMENT;
    }
    if (strcmp(id, "authenticode-verify") == 0) {
        int32_t trust_status = 0;
        oplage_authenticode_result trust_result;
        if (request == NULL || request[0] == '\0') {
            (void)snprintf(output, output_capacity,
                "Usage: run authenticode-verify <path-to-file>");
            return FA_ACTION_INVALID_ARGUMENT;
        }
        trust_result = oplage_authenticode_verify_file_utf8(
            request, &trust_status, error_text, sizeof(error_text));
        (void)snprintf(output, output_capacity,
            "Authenticode verification: %s | trust status: 0x%08lX | %s",
            oplage_authenticode_result_name(trust_result),
            (unsigned long)(uint32_t)trust_status,
            error_text[0] != '\0' ? error_text :
                "Trust policy accepted the file; revocation was not checked.");
        if (trust_result == OPLAGE_AUTHENTICODE_OK) return FA_ACTION_OK;
        if (trust_result == OPLAGE_AUTHENTICODE_PLATFORM_UNAVAILABLE) return FA_ACTION_NOT_AVAILABLE;
        if (trust_result == OPLAGE_AUTHENTICODE_INVALID_ARGUMENT) return FA_ACTION_INVALID_ARGUMENT;
        return FA_ACTION_FAILED;
    }
    if (strcmp(id, "pnp-inventory") != 0) {
        return FA_ACTION_NOT_AVAILABLE;
    }

    error_text[0] = '\0';
    result = oplage_device_inventory_read(NULL, 0u, &count,
                                           error_text, sizeof(error_text));
    if (result != OPLAGE_DEVICE_BUFFER_TOO_SMALL &&
        !(result == OPLAGE_DEVICE_OK && count == 0u)) {
        (void)snprintf(output, output_capacity,
            "PnP inventory unavailable: %s%s%s",
            oplage_device_result_name(result),
            error_text[0] != '\0' ? " — " : "", error_text);
        return FA_ACTION_FAILED;
    }
    if (count == 0u) {
        (void)snprintf(output, output_capacity,
            "PnP inventory completed: no present devices were returned.");
        return FA_ACTION_OK;
    }
    if (count > OPLAGE_DEVICE_INVENTORY_MAX) {
        (void)snprintf(output, output_capacity,
            "Inventory exceeded the fixed maximum of %u records.",
            (unsigned)OPLAGE_DEVICE_INVENTORY_MAX);
        return FA_ACTION_FAILED;
    }

    records = (oplage_device_record *)calloc(count, sizeof(*records));
    if (records == NULL) {
        (void)snprintf(output, output_capacity, "Cannot allocate bounded PnP result buffer.");
        return FA_ACTION_FAILED;
    }
    result = oplage_device_inventory_read(records, count, &count,
                                           error_text, sizeof(error_text));
    if (result != OPLAGE_DEVICE_OK) {
        (void)snprintf(output, output_capacity,
            "PnP inventory failed: %s — %s",
            oplage_device_result_name(result), error_text);
        free(records);
        return FA_ACTION_FAILED;
    }

    (void)snprintf(output, output_capacity,
        "Present Windows Plug and Play devices: %zu (read-only).\n", count);
    for (index = 0u; index < count && index < 12u; ++index) {
        const size_t used = strlen(output);
        if (used >= output_capacity) {
            free(records);
            return FA_ACTION_BUFFER_TOO_SMALL;
        }
        (void)snprintf(output + used, output_capacity - used,
            "%zu. %s | %s | %s\n",
            index + 1u, records[index].name,
            records[index].status, records[index].hardware_id);
    }
    free(records);
    return FA_ACTION_OK;
}
