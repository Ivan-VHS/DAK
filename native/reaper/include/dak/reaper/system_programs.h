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
    const char *const *categories;
    size_t category_count;
} DakSystemProgramInfo;

/* The mask uses (1U << DakSystemDomain). */
#define DAK_SYSTEM_DOMAIN_MASK(domain) (UINT32_C(1) << (uint32_t)(domain))

/* Three stable owner programs for the 563-record Pytyliki Duck catalogue. */
size_t dak_system_program_count(void);
const DakSystemProgramInfo *dak_system_program_at(size_t index);
const DakSystemProgramInfo *dak_system_program_find(DakSystemProgramId id);

/* Category mapping covers all 20 source categories and is exact-match only. */
DakSystemProgramId dak_system_program_for_category(const char *category);
int dak_system_program_owns_category(DakSystemProgramId program,
                                     const char *category);

/* Maps only operations actually declared by the current ReaperSystem ABI v1. */
DakSystemProgramId dak_system_program_for_domain(DakSystemDomain domain);
DakSystemProgramId dak_system_program_for_operation(DakSystemOperation operation);
int dak_system_program_accepts(DakSystemProgramId program,
                               DakSystemOperation operation);

/*
 * Executes an existing ReaperSystem operation through its trusted host adapter,
 * but only when the selected program owns that operation's domain.
 * Capabilities and one-MiB buffer limits are rechecked by dak_system_invoke.
 *
 * Missing callbacks, missing kernel services and missing hardware adapters
 * fail explicitly. Catalogue ownership alone never grants authority.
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
