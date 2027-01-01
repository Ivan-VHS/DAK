#ifndef K3_PARSER_H
#define K3_PARSER_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define K3_MAX_GROUPS 64u
#define K3_MAX_TEXT 256u
typedef struct { size_t count; uint16_t groups[K3_MAX_GROUPS]; uint8_t widths[K3_MAX_GROUPS]; uint8_t implicit_trailing_zero; uint8_t padded_import; uint8_t is_zero; } K3Value;
/* mode: 0 = strict canonical source, 1 = explicit K3-PAD import mode. */
/* Length-aware API: rejects embedded NUL and non-ASCII bytes within length. */
int k3_parse_n(const char *text, size_t length, int mode, K3Value *out_value);
/* Backward-compatible NUL-terminated entry point. */
int k3_parse(const char *text, int mode, K3Value *out_value);
size_t k3_group_count(const K3Value *value);
uint16_t k3_group_at(const K3Value *value, size_t index);
uint8_t k3_group_width_at(const K3Value *value, size_t index);
int k3_has_implicit_trailing_zero(const K3Value *value);
int k3_canonicalize(const K3Value *value, char *out_text, size_t capacity);
int k3_to_uint64(const K3Value *value, uint64_t *out_number);
#ifdef __cplusplus
}
#endif
#endif
