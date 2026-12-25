#ifndef DAK_REAPER_SYSTEM_PROGRAMS_H
#define DAK_REAPER_SYSTEM_PROGRAMS_H

#include <stddef.h>
#include <stdint.h>
#include "dak/reaper/system.h"

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_SYSTEM_PROGRAM_ABI_VERSION 1U
#define DAK_SYSTEM_PROGRAM_COUNT 563U

typedef enum {
    DAK_SYSTEM_PROGRAM_ACCESS_READ_ONLY = 0,
    DAK_SYSTEM_PROGRAM_ACCESS_MUTATING = 1,
    DAK_SYSTEM_PROGRAM_ACCESS_PRIVILEGED = 2
} DakSystemProgramAccess;

typedef enum {
    DAK_SYSTEM_PROGRAM_MATURITY_HOST_ABI_ROUTE = 1,
    DAK_SYSTEM_PROGRAM_MATURITY_ADAPTER_REQUIRED = 2
} DakSystemProgramMaturity;

typedef struct {
    const char *id;
    const char *command;
    const char *subsystem;
    DakSystemOperation operation;
    DakSystemProgramAccess access;
    uint8_t requires_confirmation;
    DakSystemProgramMaturity maturity;
} DakSystemProgramInfo;

typedef enum {
    DAK_SYSTEM_PROGRAM_OK = 0,
    DAK_SYSTEM_PROGRAM_INVALID_ARGUMENT,
    DAK_SYSTEM_PROGRAM_NOT_FOUND,
    DAK_SYSTEM_PROGRAM_PLAN_MISMATCH,
    DAK_SYSTEM_PROGRAM_ADAPTER_REQUIRED,
    DAK_SYSTEM_PROGRAM_CONFIRMATION_REQUIRED,
    DAK_SYSTEM_PROGRAM_BUFFER_LIMIT,
    DAK_SYSTEM_PROGRAM_HOST_REJECTED
} DakSystemProgramStatus;

typedef struct {
    DakSystemProgramStatus status;
    DakSystemStatus host_status;
    char message[160];
} DakSystemProgramError;

size_t dak_system_program_count(void);
const DakSystemProgramInfo *dak_system_program_at(size_t index);
const DakSystemProgramInfo *dak_system_program_find(const char *id_or_command);
DakSystemProgramStatus dak_system_program_validate_plan(
    const char *program_id, const char *command,
    const DakSystemProgramInfo **program, DakSystemProgramError *error
);
DakSystemProgramStatus dak_system_program_invoke(
    const DakSystemHost *host, const char *program_id, const char *command,
    const void *input, size_t input_size, void *output, size_t output_capacity,
    size_t *output_size, int confirmed, DakSystemProgramError *error
);
const char *dak_system_program_status_name(DakSystemProgramStatus status);

#ifdef __cplusplus
}
#endif
#endif
