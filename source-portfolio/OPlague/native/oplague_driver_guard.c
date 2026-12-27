/*
 * OPlague native request guard.
 *
 * This C11 boundary validates the tiny, allowlisted request vocabulary used by
 * the Python transaction client before it can invoke PnPUtil. It does not
 * perform device operations itself.
 */
#include <ctype.h>
#include <stddef.h>
#include <string.h>

#if defined(_WIN32)
#  define OPLAGUE_EXPORT __declspec(dllexport)
#else
#  define OPLAGUE_EXPORT __attribute__((visibility("default")))
#endif

static int has_text(const char *value, size_t maximum) {
    size_t length = 0U;
    if (value == NULL) {
        return 0;
    }
    while (value[length] != '\0') {
        if ((unsigned char)value[length] < 0x20U || value[length] == 0x7f) {
            return 0;
        }
        if (++length > maximum) {
            return 0;
        }
    }
    return length > 0U;
}

static int valid_device_instance(const char *value) {
    size_t index;
    size_t separators = 0U;
    if (!has_text(value, 2048U)) {
        return 0;
    }
    if (value[0] == '\\' || value[strlen(value) - 1U] == '\\') {
        return 0;
    }
    for (index = 0U; value[index] != '\0'; ++index) {
        unsigned char ch = (unsigned char)value[index];
        if (isspace(ch)) {
            return 0;
        }
        if (ch == '\\') {
            ++separators;
            continue;
        }
        if (ch == '"' || ch == '\'' || ch == '/' || ch == '*' || ch == '?' ||
            ch == '|' || ch == '<' || ch == '>' || ch == ';' || ch == '%') {
            return 0;
        }
    }
    return separators >= 1U;
}

static int valid_inf_path(const char *value) {
    size_t length;
    size_t index;
    int drive_absolute;
    int unc_absolute;

    if (!has_text(value, 32767U)) {
        return 0;
    }
    length = strlen(value);
    if (length < 6U || (length < 2U || value[length - 4U] != '.' ||
                        tolower((unsigned char)value[length - 3U]) != 'i' ||
                        tolower((unsigned char)value[length - 2U]) != 'n' ||
                        tolower((unsigned char)value[length - 1U]) != 'f')) {
        return 0;
    }

    drive_absolute = isalpha((unsigned char)value[0]) && value[1] == ':' &&
                     (value[2] == '\\' || value[2] == '/');
    unc_absolute = value[0] == '\\' && value[1] == '\\';
    if (!drive_absolute && !unc_absolute) {
        return 0;
    }

    for (index = 0U; index < length; ++index) {
        unsigned char ch = (unsigned char)value[index];
        if (ch == '*' || ch == '?' || ch == '"' || ch == '|' ||
            ch == '<' || ch == '>' || ch == '\r' || ch == '\n') {
            return 0;
        }
        if (ch == '.' && index + 1U < length && value[index + 1U] == '.') {
            int left_boundary = index == 0U || value[index - 1U] == '\\' ||
                                value[index - 1U] == '/';
            int right_boundary = index + 2U == length ||
                                 value[index + 2U] == '\\' ||
                                 value[index + 2U] == '/';
            if (left_boundary && right_boundary) {
                return 0;
            }
        }
    }
    return 1;
}

static int valid_published_inf(const char *value) {
    size_t index;
    size_t digits = 0U;
    if (!has_text(value, 32U) || strlen(value) < 8U ||
        tolower((unsigned char)value[0]) != 'o' ||
        tolower((unsigned char)value[1]) != 'e' ||
        tolower((unsigned char)value[2]) != 'm') {
        return 0;
    }
    index = 3U;
    while (isdigit((unsigned char)value[index])) {
        ++digits;
        ++index;
    }
    return digits > 0U && value[index] == '.' &&
           tolower((unsigned char)value[index + 1U]) == 'i' &&
           tolower((unsigned char)value[index + 2U]) == 'n' &&
           tolower((unsigned char)value[index + 3U]) == 'f' &&
           value[index + 4U] == '\0';
}

/* Return 0 only for a well-formed, explicitly allowlisted operation. */
OPLAGUE_EXPORT int oplague_validate_mutation_request(
    const char *operation,
    const char *target,
    const char *package_reference
) {
    if (operation == NULL || target == NULL || package_reference == NULL) {
        return 1;
    }

    if (strcmp(operation, "device.enable") == 0 ||
        strcmp(operation, "device.disable") == 0 ||
        strcmp(operation, "device.restart") == 0) {
        return valid_device_instance(target) && package_reference[0] == '\0'
            ? 0 : 2;
    }

    if (strcmp(operation, "driver.stage") == 0 ||
        strcmp(operation, "driver.install") == 0) {
        return target[0] == '\0' && valid_inf_path(package_reference)
            ? 0 : 3;
    }

    if (strcmp(operation, "driver.remove") == 0 ||
        strcmp(operation, "driver.export") == 0) {
        return target[0] == '\0' && valid_published_inf(package_reference)
            ? 0 : 4;
    }

    return 1;
}
