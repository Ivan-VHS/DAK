#ifndef VENTU_AUTOFILL_H
#define VENTU_AUTOFILL_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define VENTU_AUTOFILL_MAX_CANDIDATES 64u
#define VENTU_AUTOFILL_MAX_SELECTED 16u
#define VENTU_AUTOFILL_MAX_QUALITY 1000u
typedef struct { uint64_t provides, requires; uint32_t cost; uint16_t quality; uint8_t available, user_approved; } VentuPluginCandidate;
typedef struct { uint64_t required_capabilities, available_capabilities; uint32_t budget; size_t candidate_count; const VentuPluginCandidate *candidates; } VentuAutoFillRequest;
typedef struct { size_t selected_count; size_t selected_indices[VENTU_AUTOFILL_MAX_SELECTED]; uint64_t covered_capabilities, missing_capabilities; uint32_t total_cost; } VentuAutoFillPlan;
/* Review-only deterministic planner; never loads or executes plugins. */
int ventu_autofill_plan(const VentuAutoFillRequest *request, VentuAutoFillPlan *out_plan);
#ifdef __cplusplus
}
#endif
#endif