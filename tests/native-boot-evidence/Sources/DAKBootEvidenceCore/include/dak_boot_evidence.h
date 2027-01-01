#ifndef DAK_BOOT_EVIDENCE_H
#define DAK_BOOT_EVIDENCE_H
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
/* Accepts only the exact, currently implemented Stage 1 serial marker. */
int dak_boot_evidence_is_stage1(const char *line, size_t length);
#ifdef __cplusplus
}
#endif
#endif