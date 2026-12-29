#ifndef K3_NATIVE_BRIDGE_H
#define K3_NATIVE_BRIDGE_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
int k3_group_sequence_valid(const uint16_t *groups, size_t count);
#ifdef __cplusplus
}
#endif
#endif
