#ifndef DAKBOOT_CONFIG_H
#define DAKBOOT_CONFIG_H

#include <stddef.h>
#include <stdint.h>

#define DAKBOOT_CONFIG_KERNEL_CAPACITY 128u
#define DAKBOOT_CONFIG_LABEL_CAPACITY 32u
#define DAKBOOT_CONFIG_CMDLINE_CAPACITY 256u

typedef enum dakboot_config_status {
    DAKBOOT_CONFIG_OK = 0,
    DAKBOOT_CONFIG_INVALID_ARGUMENT = -1,
    DAKBOOT_CONFIG_TOO_LARGE = -2,
    DAKBOOT_CONFIG_SYNTAX_ERROR = -3,
    DAKBOOT_CONFIG_UNKNOWN_KEY = -4,
    DAKBOOT_CONFIG_DUPLICATE_KEY = -5,
    DAKBOOT_CONFIG_INVALID_VALUE = -6,
    DAKBOOT_CONFIG_MISSING_KERNEL = -7
} dakboot_config_status;

typedef struct dakboot_config {
    uint32_t timeout_seconds;
    char label[DAKBOOT_CONFIG_LABEL_CAPACITY];
    char kernel_path[DAKBOOT_CONFIG_KERNEL_CAPACITY];
    char command_line[DAKBOOT_CONFIG_CMDLINE_CAPACITY];
} dakboot_config;

dakboot_config_status dakboot_config_parse(
    const char *data,
    size_t length,
    dakboot_config *config
);

const char *dakboot_config_status_name(dakboot_config_status status);

#endif
