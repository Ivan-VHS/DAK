#ifndef DAK_REAPER_SYSTEM_PROGRAMS_H
#define DAK_REAPER_SYSTEM_PROGRAMS_H

#include "dak/reaper/system.h"

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_SYSTEM_PROGRAMS_ABI_VERSION 1U
#define DAK_SYSTEM_PROGRAMS_CATALOGUE_COUNT 563U

typedef enum DakSystemProgramId {
    DAK_SYSTEM_PROGRAM_INVALID = 0,
    DAK_SYSTEM_PROGRAM_CORE = 1,
    DAK_SYSTEM_PROGRAM_STORAGE = 2,
    DAK_SYSTEM_PROGRAM_NET = 3
} DakSystemProgramId;

typedef struct DakSystemProgramInfo {
    DakSystemProgramId id;
    const char *name;
    const char *reaper_module;
    uint32_t domain_mask;
    uint32_t catalogue_records;
} DakSystemProgramInfo;

/* The mask uses (1U << DakSystemDomain). */
#define DAK_SYSTEM_DOMAIN_MASK(domain) (UINT32_C(1) << (uint32_t)(domain))

/* Stable, three-owner registry. Existing source IDs remain unchanged. */
size_t dak_system_program_count(void);
const DakSystemProgramInfo *dak_system_program_at(size_t index);
const DakSystemProgramInfo *dak_system_program_find(DakSystemProgramId id);
DakSystemProgramId dak_system_program_for_domain(DakSystemDomain domain);
DakSystemProgramId dak_system_program_for_operation(DakSystemOperation operation);
int dak_system_program_accepts(DakSystemProgramId program,
                               DakSystemOperation operation);

/*
 * Executes an existing ReaperSystem operation through its trusted host adapter,
 * but only when the selected program owns that operation's domain.
 * Capabilities and one-MiB buffer limits are rechecked by dak_system_invoke.
 *
 * A missing host callback returns DAK_SYSTEM_ADAPTER_UNAVAILABLE. This is an
 * explicit integration boundary, not a successful no-op implementation.
 */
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
);

#ifdef __cplusplus
}
#endif

#endif
