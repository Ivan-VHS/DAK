#ifndef DAK_MOBILE_CAPABILITY_H
#define DAK_MOBILE_CAPABILITY_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define DAK_MOBILE_CAP_ABI_VERSION 1u
#define DAK_MOBILE_CAP_MAX_GRANTS 16u
#define DAK_MOBILE_CAP_ID_MAX 64u
#define DAK_MOBILE_CAP_AUDIT_CAPACITY 32u
#define DAK_MOBILE_CAP_MAX_PAYLOAD_BYTES 16384u
typedef enum dak_mobile_cap_status { DAK_MOBILE_CAP_OK=0, DAK_MOBILE_CAP_INVALID_ARGUMENT=1, DAK_MOBILE_CAP_NOT_ALLOWLISTED=2, DAK_MOBILE_CAP_NOT_GRANTED=3, DAK_MOBILE_CAP_STALE_EPOCH=4, DAK_MOBILE_CAP_EXPIRED=5, DAK_MOBILE_CAP_QUOTA_EXHAUSTED=6, DAK_MOBILE_CAP_PAYLOAD_TOO_LARGE=7, DAK_MOBILE_CAP_CAPACITY=8, DAK_MOBILE_CAP_EPOCH_EXHAUSTED=9 } dak_mobile_cap_status;
typedef struct dak_mobile_cap_grant_record { char capability[DAK_MOBILE_CAP_ID_MAX]; uint64_t expires_at_ns; uint32_t call_limit, calls_used; uint8_t active, reserved[7]; } dak_mobile_cap_grant_record;
typedef struct dak_mobile_cap_audit_event { uint64_t sequence, timestamp_ns; uint32_t status, payload_bytes; char capability[DAK_MOBILE_CAP_ID_MAX]; } dak_mobile_cap_audit_event;
typedef struct dak_mobile_cap_session { uint32_t abi_version, struct_size; uint64_t epoch, next_sequence; uint32_t grant_count, audit_count, audit_next, reserved; dak_mobile_cap_grant_record grants[DAK_MOBILE_CAP_MAX_GRANTS]; dak_mobile_cap_audit_event audit[DAK_MOBILE_CAP_AUDIT_CAPACITY]; } dak_mobile_cap_session;
/* Host authentication is a prerequisite; this core enforces local policy only. */
dak_mobile_cap_status dak_mobile_cap_session_init(dak_mobile_cap_session *, uint64_t authenticated_epoch);
dak_mobile_cap_status dak_mobile_cap_grant(dak_mobile_cap_session *, const char *, uint64_t expires_at_ns, uint32_t call_limit);
dak_mobile_cap_status dak_mobile_cap_revoke(dak_mobile_cap_session *, const char *);
dak_mobile_cap_status dak_mobile_cap_revoke_all(dak_mobile_cap_session *);
dak_mobile_cap_status dak_mobile_cap_authorize(dak_mobile_cap_session *, const char *, uint64_t request_epoch, uint64_t now_ns, size_t payload_bytes);
size_t dak_mobile_cap_audit_copy(const dak_mobile_cap_session *, dak_mobile_cap_audit_event *, size_t capacity);
int dak_mobile_cap_is_allowlisted(const char *);
#ifdef __cplusplus
}
#endif
#endif
