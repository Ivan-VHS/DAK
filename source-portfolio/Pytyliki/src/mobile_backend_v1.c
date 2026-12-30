#include "mobile_backend_v1.h"
#include <inttypes.h>
#include <stdio.h>
#include <string.h>

uint32_t pytyliki_mobile_backend_abi_v1(void) {
    return PYTYLIKI_MOBILE_BACKEND_ABI_V1;
}
static int append_json_string(char *out, size_t capacity, size_t *used,
                              const char *value) {
    const unsigned char *p = (const unsigned char *)value;
    if (*used >= capacity) return 0;
    out[(*used)++] = '"';
    while (*p != 0u) {
        char escaped[7]; size_t count = 1u;
        if (*p == '"' || *p == '\\') {
            escaped[0] = '\\'; escaped[1] = (char)*p; count = 2u;
        } else if (*p < 0x20u) {
            (void)snprintf(escaped, sizeof escaped, "\\u%04x", (unsigned)*p);
            count = 6u;
        } else escaped[0] = (char)*p;
        if (count > capacity - *used) return 0;
        memcpy(out + *used, escaped, count); *used += count; ++p;
    }
    if (*used >= capacity) return 0;
    out[(*used)++] = '"';
    return 1;
}
int32_t pytyliki_mobile_device_snapshot_json_v1(
    char *out, uint64_t out_capacity, uint64_t *required_capacity) {
    pl_ni_snapshot snapshot;
    char buffer[512]; size_t used = 0u; int written; int32_t status;
    if (required_capacity == NULL || (out == NULL && out_capacity != 0u) ||
        out_capacity > (uint64_t)SIZE_MAX)
        return PYTYLIKI_ABI_INVALID_ARGUMENT;
    *required_capacity = 0u;
    if (out != NULL && out_capacity > 0u) out[0] = '\0';
    status = pytyliki_v1_native_snapshot_collect(&snapshot, (uint64_t)sizeof snapshot);
    if (status != PYTYLIKI_ABI_OK) return status;
    written = snprintf(buffer, sizeof buffer,
        "{\"schema\":\"%s\",\"api_abi\":%u,\"native_abi\":%u,"
        "\"status\":\"ok\",\"source\":",
        PYTYLIKI_MOBILE_BACKEND_JSON_SCHEMA, PYTYLIKI_MOBILE_BACKEND_ABI_V1,
        snapshot.abi_version);
    if (written < 0 || (size_t)written >= sizeof buffer)
        return PYTYLIKI_ABI_NATIVE_ERROR;
    used = (size_t)written;
    if (!append_json_string(buffer, sizeof buffer, &used, snapshot.provenance.platform))
        return PYTYLIKI_ABI_NATIVE_ERROR;
    written = snprintf(buffer + used, sizeof buffer - used,
        ",\"generation\":%" PRIu64 ",\"fingerprint\":%" PRIu64
        ",\"cpu_count\":%u,\"cache_count\":%u,\"numa_count\":%u,"
        "\"memory_total_bytes\":%" PRIu64 ",\"memory_available_bytes\":%" PRIu64
        ",\"isa_mask\":%" PRIu64 ",\"isa_scope\":%u,"
        "\"evidence\":{\"topology\":%u,\"isa\":%u,\"memory\":%u}}",
        snapshot.provenance.generation, snapshot.provenance.snapshot_fingerprint,
        snapshot.cpu_count, snapshot.cache_count, snapshot.numa_count,
        snapshot.total_memory_bytes, snapshot.available_memory_bytes, snapshot.isa_mask,
        snapshot.provenance.isa_scope, snapshot.provenance.topology_state,
        snapshot.provenance.isa_state, snapshot.provenance.memory_state);
    if (written < 0 || (size_t)written >= sizeof buffer - used)
        return PYTYLIKI_ABI_NATIVE_ERROR;
    used += (size_t)written;
    if (used == SIZE_MAX) return PYTYLIKI_ABI_LIMIT_EXCEEDED;
    *required_capacity = (uint64_t)(used + 1u);
    if (out_capacity < (uint64_t)(used + 1u)) {
        if (out != NULL && out_capacity > 0u) out[0] = '\0';
        return PYTYLIKI_ABI_BUFFER_TOO_SMALL;
    }
    memcpy(out, buffer, used); out[used] = '\0';
    return PYTYLIKI_ABI_OK;
}
