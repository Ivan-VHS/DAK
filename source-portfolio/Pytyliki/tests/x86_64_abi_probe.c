#include "flow_contract.h"
#include "layout_contract.h"
#include "kremniy_frontend.h"
#include "low_level_contract.h"

#include <limits.h>
#include <stddef.h>
#include <stdint.h>

#if !defined(__x86_64__) || !defined(__LP64__) || defined(_WIN32)
#error "This ABI probe requires the x86_64 System V LP64 target."
#endif

_Static_assert(CHAR_BIT == 8, "v1 requires 8-bit bytes");
_Static_assert(sizeof(void *) == 8, "LP64 pointer width");
_Static_assert(sizeof(long) == 8, "LP64 long width");
_Static_assert(sizeof(int) == 4, "LP64 int width");

_Static_assert(sizeof(pl_ll_target) == 96, "pl_ll_target size");
_Static_assert(_Alignof(pl_ll_target) == 8, "pl_ll_target alignment");
_Static_assert(offsetof(pl_ll_target, clock_min_hz) == 72, "target clock offset");
_Static_assert(sizeof(pl_ll_memory_region) == 64, "memory region size");
_Static_assert(offsetof(pl_ll_memory_map, regions) == 16, "memory map region offset");

_Static_assert(sizeof(pl_flow_stage_v1) == 88, "flow stage size");
_Static_assert(offsetof(pl_flow_stage_v1, required_effects) == 40, "flow stage effects offset");
_Static_assert(sizeof(pl_flow_plan_v1) == 72, "flow plan size");
_Static_assert(offsetof(pl_flow_plan_v1, stages) == 56, "flow plan stages offset");
_Static_assert(sizeof(pl_flow_error_v1) == 184, "flow error size");

_Static_assert(sizeof(pl_layout_field_v1) == 80, "layout field descriptor size");
_Static_assert(offsetof(pl_layout_field_v1, offset) == 40, "layout field offset member");
_Static_assert(sizeof(pl_layout_type_v1) == 64, "layout type descriptor size");
_Static_assert(offsetof(pl_layout_type_v1, fields) == 56, "layout type fields pointer");
_Static_assert(sizeof(pl_layout_error_v1) == 112, "layout error descriptor size");
_Static_assert(sizeof(kremniy_report_v1) == 172, "KREMNIY frontend report size");
_Static_assert(offsetof(kremniy_report_v1, region_count) == 24, "KREMNIY region count offset");
_Static_assert(offsetof(kremniy_report_v1, message) == 44, "KREMNIY report message offset");

int main(void) {
    const uint32_t marker = UINT32_C(1);
    const unsigned char *bytes = (const unsigned char *)&marker;
    return bytes[0] == 1u ? 0 : 1;
}
