#ifndef DAK_REAPER_CODEGEN_DAK_DABI64_H
#define DAK_REAPER_CODEGEN_DAK_DABI64_H

#include <stddef.h>
#include <stdio.h>

#include "reaper/ir.h"

#ifdef __cplusplus
extern "C" {
#endif

/* The freestanding DABI64 expression backend deliberately has a bounded IR
 * surface. Reaper owns the IR contract; DAK owns this target ABI backend. */
#define DAK_DABI64_CODEGEN_MAX_NODES 4096u

typedef struct {
    size_t node_index;
    char message[192];
} DakDabi64CodegenError;

int reaper_codegen_dak_dabi64_v1(
    const ReaperIrModule *module,
    FILE *output,
    DakDabi64CodegenError *error
);

#ifdef __cplusplus
}
#endif

#endif
