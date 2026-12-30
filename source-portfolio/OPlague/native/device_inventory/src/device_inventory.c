#include "oplage/device_inventory.h"

#include <limits.h>
#include <stdio.h>
#include <string.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <setupapi.h>
#include <cfgmgr32.h>

static void set_error(char *destination, size_t capacity, const char *message)
{
    if (destination != NULL && capacity > 0u) {
        (void)snprintf(destination, capacity, "%s", message);
    }
}

static void wide_to_utf8(const wchar_t *source, char *destination,
                         size_t capacity)
{
    int converted;

    if (destination == NULL || capacity == 0u) {
        return;
    }
    destination[0] = '\0';
    if (source == NULL || source[0] == L'\0') {
        return;
    }
    if (capacity > (size_t)INT_MAX) {
        return;
    }
    converted = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS,
                                    source, -1, destination,
                                    (int)capacity, NULL, NULL);
    if (converted == 0) {
        destination[0] = '\0';
    }
}

static void read_device_property(HDEVINFO set, SP_DEVINFO_DATA *device,
                                 DWORD property, char *destination,
                                 size_t capacity)
{
    WCHAR value[2048];
    DWORD property_type = 0u;
    DWORD required = 0u;
    BOOL success;

    if (destination == NULL || capacity == 0u) {
        return;
    }
    destination[0] = '\0';
    ZeroMemory(value, sizeof(value));
    success = SetupDiGetDeviceRegistryPropertyW(
        set, device, property, &property_type,
        (PBYTE)value, (DWORD)sizeof(value), &required);
    if (!success) {
        return;
    }
    if (property_type == REG_MULTI_SZ) {
        value[sizeof(value) / sizeof(value[0]) - 1u] = L'\0';
    }
    wide_to_utf8(value, destination, capacity);
}

static void read_instance_id(HDEVINFO set, SP_DEVINFO_DATA *device,
                             char *destination, size_t capacity)
{
    WCHAR value[1024];

    ZeroMemory(value, sizeof(value));
    if (SetupDiGetDeviceInstanceIdW(set, device, value,
            (DWORD)(sizeof(value) / sizeof(value[0])), NULL)) {
        wide_to_utf8(value, destination, capacity);
    } else if (destination != NULL && capacity > 0u) {
        destination[0] = '\0';
    }
}

static void make_record(HDEVINFO set, SP_DEVINFO_DATA *device,
                        oplage_device_record *record)
{
    ULONG node_status = 0u;
    ULONG problem = 0u;

    ZeroMemory(record, sizeof(*record));
    read_device_property(set, device, SPDRP_FRIENDLYNAME,
                         record->name, sizeof(record->name));
    if (record->name[0] == '\0') {
        read_device_property(set, device, SPDRP_DEVICEDESC,
                             record->name, sizeof(record->name));
    }
    if (record->name[0] == '\0') {
        (void)snprintf(record->name, sizeof(record->name), "%s",
                       "Unnamed PnP device");
    }

    read_device_property(set, device, SPDRP_MFG,
                         record->manufacturer, sizeof(record->manufacturer));
    read_device_property(set, device, SPDRP_HARDWAREID,
                         record->hardware_id, sizeof(record->hardware_id));
    read_instance_id(set, device, record->instance_id,
                     sizeof(record->instance_id));

    if (CM_Get_DevNode_Status(&node_status, &problem,
            device->DevInst, 0u) == CR_SUCCESS) {
        record->problem_code = (unsigned long)problem;
        if (problem == 0u) {
            (void)snprintf(record->status, sizeof(record->status), "%s",
                           "present");
        } else {
            (void)snprintf(record->status, sizeof(record->status),
                           "problem:%lu", (unsigned long)problem);
        }
    } else {
        (void)snprintf(record->status, sizeof(record->status), "%s",
                       "status-unknown");
    }
}

oplage_device_result oplage_device_inventory_read(
    oplage_device_record *records,
    size_t capacity,
    size_t *count,
    char *error_text,
    size_t error_capacity)
{
    HDEVINFO devices;
    size_t total = 0u;
    DWORD index;

    if (count == NULL || (records == NULL && capacity != 0u)) {
        set_error(error_text, error_capacity, "Invalid output buffer arguments.");
        return OPLAGE_DEVICE_INVALID_ARGUMENT;
    }
    *count = 0u;
    set_error(error_text, error_capacity, "");

    devices = SetupDiGetClassDevsW(NULL, NULL, NULL,
                                    DIGCF_PRESENT | DIGCF_ALLCLASSES);
    if (devices == INVALID_HANDLE_VALUE) {
        set_error(error_text, error_capacity,
                  "SetupDiGetClassDevsW failed.");
        return OPLAGE_DEVICE_SYSTEM_ERROR;
    }

    {
        int truncated = 0;
        for (index = 0u; ; ++index) {
            SP_DEVINFO_DATA device;
            oplage_device_record current;

            ZeroMemory(&device, sizeof(device));
            device.cbSize = (DWORD)sizeof(device);
            if (!SetupDiEnumDeviceInfo(devices, index, &device)) {
                const DWORD last_error = GetLastError();
                if (last_error == ERROR_NO_MORE_ITEMS) {
                    break;
                }
                SetupDiDestroyDeviceInfoList(devices);
                set_error(error_text, error_capacity,
                          "SetupDiEnumDeviceInfo failed.");
                return OPLAGE_DEVICE_SYSTEM_ERROR;
            }

            if (total >= OPLAGE_DEVICE_INVENTORY_MAX) {
                truncated = 1;
                break;
            }

            make_record(devices, &device, &current);
            if (records != NULL && total < capacity) {
                records[total] = current;
            }
            ++total;
        }
        if (truncated) {
            SetupDiDestroyDeviceInfoList(devices);
            *count = total;
            set_error(error_text, error_capacity,
                      "Device enumeration exceeded the configured hard limit.");
            return OPLAGE_DEVICE_BUFFER_TOO_SMALL;
        }
    }

    SetupDiDestroyDeviceInfoList(devices);
    *count = total;

    if (total > capacity) {
        set_error(error_text, error_capacity,
                  "Output buffer is too small; *count contains the required size.");
        return OPLAGE_DEVICE_BUFFER_TOO_SMALL;
    }
    return OPLAGE_DEVICE_OK;
}

#else

oplage_device_result oplage_device_inventory_read(
    oplage_device_record *records,
    size_t capacity,
    size_t *count,
    char *error_text,
    size_t error_capacity)
{
    (void)records;
    (void)capacity;
    if (count != NULL) {
        *count = 0u;
    }
    if (error_text != NULL && error_capacity > 0u) {
        (void)snprintf(error_text, error_capacity,
                       "%s", "Windows SetupAPI provider is unavailable on this platform.");
    }
    return count == NULL || (records == NULL && capacity != 0u)
        ? OPLAGE_DEVICE_INVALID_ARGUMENT
        : OPLAGE_DEVICE_PLATFORM_UNAVAILABLE;
}

#endif

const char *oplage_device_result_name(oplage_device_result result)
{
    switch (result) {
    case OPLAGE_DEVICE_OK: return "ok";
    case OPLAGE_DEVICE_BUFFER_TOO_SMALL: return "buffer-too-small";
    case OPLAGE_DEVICE_INVALID_ARGUMENT: return "invalid-argument";
    case OPLAGE_DEVICE_PLATFORM_UNAVAILABLE: return "platform-unavailable";
    case OPLAGE_DEVICE_SYSTEM_ERROR: return "system-error";
    default: return "unknown";
    }
}
