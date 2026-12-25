#include "dak/reaper/system_programs.h"

#include <stdio.h>
#include <string.h>

#define DOMAIN_BIT(domain_) DAK_SYSTEM_DOMAIN_MASK(domain_)
#define DOMAINS_CORE (DOMAIN_BIT(DAK_SYSTEM_DOMAIN_PROCESS) | \
                      DOMAIN_BIT(DAK_SYSTEM_DOMAIN_THREAD) | \
                      DOMAIN_BIT(DAK_SYSTEM_DOMAIN_SYNC) | \
                      DOMAIN_BIT(DAK_SYSTEM_DOMAIN_CLOCK) | \
                      DOMAIN_BIT(DAK_SYSTEM_DOMAIN_DESKTOP))
#define DOMAINS_STORAGE DOMAIN_BIT(DAK_SYSTEM_DOMAIN_FILESYSTEM)
#define DOMAINS_NET (DOMAIN_BIT(DAK_SYSTEM_DOMAIN_NETWORK) | \
                     DOMAIN_BIT(DAK_SYSTEM_DOMAIN_CRYPTO))

static const char *const CORE_CATEGORIES[] = {
    "boot-recovery",
    "configuration-environment",
    "desktop-input",
    "developer-build",
    "hardware-device",
    "memory-management",
    "process-job-control",
    "resource-power",
    "service-ipc",
    "system-diagnostics",
    "system-management",
    "user-session",
    "virtualization-isolation"
};

static const char *const STORAGE_CATEGORIES[] = {
    "archive-compression",
    "backup-integrity",
    "package-management",
    "storage-filesystem",
    "text-data"
};

static const char *const NET_CATEGORIES[] = {
    "networking",
    "security-identity"
};

static const DakSystemProgramInfo PROGRAMS[] = {
    { DAK_SYSTEM_PROGRAM_CORE, "Duck Core", "kernel/duck_core.rpr",
      DOMAINS_CORE, 361U, CORE_CATEGORIES,
      sizeof(CORE_CATEGORIES) / sizeof(CORE_CATEGORIES[0]) },
    { DAK_SYSTEM_PROGRAM_STORAGE, "Duck Storage", "kernel/duck_storage.rpr",
      DOMAINS_STORAGE, 132U, STORAGE_CATEGORIES,
      sizeof(STORAGE_CATEGORIES) / sizeof(STORAGE_CATEGORIES[0]) },
    { DAK_SYSTEM_PROGRAM_NET, "Duck Net", "kernel/duck_net.rpr",
      DOMAINS_NET, 70U, NET_CATEGORIES,
      sizeof(NET_CATEGORIES) / sizeof(NET_CATEGORIES[0]) }
};

static void set_program_error(DakSystemError *error, DakSystemStatus status,
                              DakSystemOperation operation,
                              const char *message) {
    if (error == NULL) return;
    error->status = status;
    error->operation = operation;
    (void)snprintf(error->message, sizeof(error->message), "%s", message);
}

static int text_equal(const char *left, const char *right) {
    if (left == NULL || right == NULL) return 0;
    return strcmp(left, right) == 0;
}

size_t dak_system_program_count(void) {
    return sizeof(PROGRAMS) / sizeof(PROGRAMS[0]);
}

const DakSystemProgramInfo *dak_system_program_at(size_t index) {
    return index < dak_system_program_count() ? &PROGRAMS[index] : NULL;
}

const DakSystemProgramInfo *dak_system_program_find(DakSystemProgramId id) {
    size_t index;
    for (index = 0U; index < dak_system_program_count(); ++index) {
        if (PROGRAMS[index].id == id) return &PROGRAMS[index];
    }
    return NULL;
}

DakSystemProgramId dak_system_program_for_category(const char *category) {
    size_t program_index;
    if (category == NULL || category[0] == '\0')
        return DAK_SYSTEM_PROGRAM_INVALID;

    for (program_index = 0U; program_index < dak_system_program_count();
         ++program_index) {
        const DakSystemProgramInfo *program = &PROGRAMS[program_index];
        size_t category_index;
        for (category_index = 0U; category_index < program->category_count;
             ++category_index) {
            if (text_equal(program->categories[category_index], category))
                return program->id;
        }
    }
    return DAK_SYSTEM_PROGRAM_INVALID;
}

int dak_system_program_owns_category(DakSystemProgramId program,
                                     const char *category) {
    return dak_system_program_find(program) != NULL &&
           dak_system_program_for_category(category) == program;
}

DakSystemProgramId dak_system_program_for_domain(DakSystemDomain domain) {
    uint32_t domain_bit;
    size_t index;

    if (domain <= DAK_SYSTEM_DOMAIN_INVALID ||
        (uint32_t)domain >= (uint32_t)(sizeof(uint32_t) * 8U))
        return DAK_SYSTEM_PROGRAM_INVALID;

    domain_bit = DOMAIN_BIT(domain);
    for (index = 0U; index < dak_system_program_count(); ++index) {
        if ((PROGRAMS[index].domain_mask & domain_bit) != 0U)
            return PROGRAMS[index].id;
    }
    return DAK_SYSTEM_PROGRAM_INVALID;
}

DakSystemProgramId dak_system_program_for_operation(DakSystemOperation operation) {
    const DakSystemOperationInfo *info = dak_system_operation_find(operation);
    return info == NULL ? DAK_SYSTEM_PROGRAM_INVALID
                        : dak_system_program_for_domain(info->domain);
}

int dak_system_program_accepts(DakSystemProgramId program,
                               DakSystemOperation operation) {
    return dak_system_program_for_operation(operation) == program &&
           dak_system_program_find(program) != NULL;
}

DakSystemStatus dak_system_program_invoke(
    DakSystemProgramId program,
    const DakSystemHost *host,
    DakSystemOperation operation,
    const void *input,
    size_t input_size,
    void *output,
    size_t output_capacity,
    size_t *output_size,
    DakSystemError *error
) {
    const DakSystemProgramInfo *program_info = dak_system_program_find(program);
    const DakSystemOperationInfo *operation_info =
        dak_system_operation_find(operation);

    if (output_size == NULL) {
        set_program_error(error, DAK_SYSTEM_INVALID_ARGUMENT, operation,
                          "output_size is required");
        return DAK_SYSTEM_INVALID_ARGUMENT;
    }
    *output_size = 0U;

    if (program_info == NULL) {
        set_program_error(error, DAK_SYSTEM_INVALID_ARGUMENT, operation,
                          "unknown system program identifier");
        return DAK_SYSTEM_INVALID_ARGUMENT;
    }
    if (operation_info == NULL) {
        set_program_error(error, DAK_SYSTEM_UNKNOWN_OPERATION, operation,
                          "operation is not registered in ReaperSystem ABI v1");
        return DAK_SYSTEM_UNKNOWN_OPERATION;
    }
    if ((program_info->domain_mask & DOMAIN_BIT(operation_info->domain)) == 0U) {
        set_program_error(error, DAK_SYSTEM_DOMAIN_MISMATCH, operation,
                          "operation belongs to a different Duck system program");
        return DAK_SYSTEM_DOMAIN_MISMATCH;
    }
    if (host == NULL || host->dispatch == NULL) {
        set_program_error(error, DAK_SYSTEM_ADAPTER_UNAVAILABLE, operation,
                          "the selected system host has no native adapter");
        return DAK_SYSTEM_ADAPTER_UNAVAILABLE;
    }

    return dak_system_invoke(host, operation, input, input_size,
                             output, output_capacity, output_size, error);
}

#undef DOMAINS_NET
#undef DOMAINS_STORAGE
#undef DOMAINS_CORE
#undef DOMAIN_BIT
