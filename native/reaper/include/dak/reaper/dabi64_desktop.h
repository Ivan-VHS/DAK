#ifndef DAK_DABI64_DESKTOP_H
#define DAK_DABI64_DESKTOP_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define DAK_DABI64_DESKTOP_ABI_VERSION 1U
#define DAK_DABI64_DESKTOP_MAX_PAYLOAD_BYTES (64U * 1024U)
typedef enum {
 DAK_DABI64_DESKTOP_STATUS_OK = 0,
 DAK_DABI64_DESKTOP_STATUS_INVALID_ARGUMENT = 1,
 DAK_DABI64_DESKTOP_STATUS_UNSUPPORTED_ABI = 2,
 DAK_DABI64_DESKTOP_STATUS_UNKNOWN_OPERATION = 3,
 DAK_DABI64_DESKTOP_STATUS_ACCESS_DENIED = 4,
 DAK_DABI64_DESKTOP_STATUS_BUFFER_TOO_LARGE = 5,
 DAK_DABI64_DESKTOP_STATUS_INVALID_HANDLE = 6,
 DAK_DABI64_DESKTOP_STATUS_TRY_AGAIN = 7,
 DAK_DABI64_DESKTOP_STATUS_INTERNAL = 8,
 DAK_DABI64_DESKTOP_STATUS_MALFORMED_FRAME = 9
} DakDabi64DesktopStatus;
/* Fixed-width little-endian wire header. No native pointers or authority claims. */
typedef struct {
 uint32_t struct_size;
 uint16_t abi_version;
 uint16_t operation;
 uint32_t flags;
 uint32_t payload_size;
 uint64_t request_id;
 uint64_t object_handle;
 uint64_t sequence;
} DakDabi64DesktopRequestV1;
typedef struct {
 uint32_t struct_size;
 uint16_t abi_version;
 uint16_t status;
 uint32_t flags;
 uint32_t payload_size;
 uint64_t request_id;
 uint64_t object_handle;
} DakDabi64DesktopResponseV1;

#if defined(__cplusplus)
# define DAK_DABI64_STATIC_ASSERT(condition, message) static_assert((condition), message)
# define DAK_DABI64_ALIGNOF(type) alignof(type)
#else
# define DAK_DABI64_STATIC_ASSERT(condition, message) _Static_assert((condition), message)
# define DAK_DABI64_ALIGNOF(type) _Alignof(type)
#endif
DAK_DABI64_STATIC_ASSERT(sizeof(DakDabi64DesktopRequestV1) == 40U,
                            "DABI64 request v1 size changed");
DAK_DABI64_STATIC_ASSERT(DAK_DABI64_ALIGNOF(DakDabi64DesktopRequestV1) == 8U,
                            "DABI64 request v1 alignment changed");
DAK_DABI64_STATIC_ASSERT(offsetof(DakDabi64DesktopRequestV1, request_id) == 16U,
                            "DABI64 request v1 request_id offset changed");
DAK_DABI64_STATIC_ASSERT(offsetof(DakDabi64DesktopRequestV1, object_handle) == 24U,
                            "DABI64 request v1 object_handle offset changed");
DAK_DABI64_STATIC_ASSERT(offsetof(DakDabi64DesktopRequestV1, sequence) == 32U,
                            "DABI64 request v1 sequence offset changed");
DAK_DABI64_STATIC_ASSERT(sizeof(DakDabi64DesktopResponseV1) == 32U,
                            "DABI64 response v1 size changed");
DAK_DABI64_STATIC_ASSERT(DAK_DABI64_ALIGNOF(DakDabi64DesktopResponseV1) == 8U,
                            "DABI64 response v1 alignment changed");
DAK_DABI64_STATIC_ASSERT(offsetof(DakDabi64DesktopResponseV1, request_id) == 16U,
                            "DABI64 response v1 request_id offset changed");
DAK_DABI64_STATIC_ASSERT(offsetof(DakDabi64DesktopResponseV1, object_handle) == 24U,
                            "DABI64 response v1 object_handle offset changed");
#undef DAK_DABI64_STATIC_ASSERT
#undef DAK_DABI64_ALIGNOF

DakDabi64DesktopStatus dak_dabi64_desktop_request_validate(
 const DakDabi64DesktopRequestV1 *request, size_t frame_size);
DakDabi64DesktopStatus dak_dabi64_desktop_response_validate(
 const DakDabi64DesktopResponseV1 *response, size_t frame_size);
const char *dak_dabi64_desktop_status_name(DakDabi64DesktopStatus status);
#ifdef __cplusplus
}
#endif
#endif
