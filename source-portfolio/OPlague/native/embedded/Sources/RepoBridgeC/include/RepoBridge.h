#ifndef OPL_EVIDENCE_BRIDGE_H
#define OPL_EVIDENCE_BRIDGE_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
ptrdiff_t opl_evidence_find_byte(const uint8_t *bytes, size_t length, uint8_t value);
int opl_evidence_text_is_safe(const uint8_t *bytes, size_t length);
#ifdef __cplusplus
}
#endif
#endif
