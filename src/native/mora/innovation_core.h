#ifndef DAK_MORA_INNOVATION_CORE_H
#define DAK_MORA_INNOVATION_CORE_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define MORA_INNOVATION_MAX_WINDOWS 8u
#define MORA_INNOVATION_MAX_SPATIAL_ZONES 16u
#define MORA_INNOVATION_MAX_CONTEXT_ITEMS 16u
#define MORA_INNOVATION_CHRONO_NAME_CAP 96u
#define MORA_INNOVATION_SHA256_HEX_SIZE 65u
#define MORA_INNOVATION_PEER_ID_CAP 64u
#define MORA_INNOVATION_CONTEXT_ID_CAP 32u
#define MORA_INNOVATION_CONTEXT_TITLE_CAP 96u
#define MORA_INNOVATION_MAX_CHRONO_FILE_BYTES (UINT64_C(8) * UINT64_C(1024) * UINT64_C(1024))
#define MORA_INNOVATION_MAX_CONTEXT_BYTES (UINT32_C(16) * UINT32_C(1024))

typedef enum mora_innovation_result {
    MORA_INNOVATION_OK = 0,
    MORA_INNOVATION_INVALID_ARGUMENT = 1,
    MORA_INNOVATION_LIMIT_EXCEEDED = 2,
    MORA_INNOVATION_POLICY_DENIED = 3,
    MORA_INNOVATION_EXPIRED = 4
} mora_innovation_result;

typedef struct mora_rect_i32 { int32_t x, y, width, height; } mora_rect_i32;
typedef struct mora_tile_plan {
    uint32_t count;
    mora_rect_i32 windows[MORA_INNOVATION_MAX_WINDOWS];
} mora_tile_plan;
typedef struct mora_chrono_descriptor {
    uint64_t id, timestamp_ms, size_bytes;
    char display_name[MORA_INNOVATION_CHRONO_NAME_CAP];
    char sha256_hex[MORA_INNOVATION_SHA256_HEX_SIZE];
} mora_chrono_descriptor;
typedef struct mora_sandbox_request {
    uint32_t cpu_quota_percent, memory_mib, storage_mib, process_limit;
} mora_sandbox_request;
typedef struct mora_spatial_zone { uint32_t id; int16_t x_milli, y_milli, z_milli; } mora_spatial_zone;
typedef struct mora_peer_offer {
    uint32_t version;
    char peer_id[MORA_INNOVATION_PEER_ID_CAP];
    uint64_t expires_at_ms, requested_capabilities;
} mora_peer_offer;
typedef struct mora_context_item {
    char app_id[MORA_INNOVATION_CONTEXT_ID_CAP];
    char title[MORA_INNOVATION_CONTEXT_TITLE_CAP];
    uint32_t metadata_bytes;
} mora_context_item;

typedef enum mora_sleep_profile {
    MORA_SLEEP_AWAKE = 0, MORA_SLEEP_QUIET = 1, MORA_SLEEP_DEEP_FOCUS = 2
} mora_sleep_profile;
typedef enum mora_chameleon_profile {
    MORA_CHAMELEON_STUDIO = 0, MORA_CHAMELEON_FOCUS = 1, MORA_CHAMELEON_PRESENTATION = 2
} mora_chameleon_profile;

mora_innovation_result mora_plan_window_tiles(uint32_t screen_width, uint32_t screen_height,
    uint32_t window_count, uint32_t gutter, mora_tile_plan *plan);
uint32_t mora_attention_density(uint32_t visible_windows, uint32_t pending_operations,
    uint32_t unread_notifications);
mora_innovation_result mora_chrono_validate(const mora_chrono_descriptor *descriptor,
    uint64_t maximum_file_bytes);
mora_innovation_result mora_sandbox_validate(const mora_sandbox_request *request);
mora_innovation_result mora_kinetic_step(int64_t *position_milli,
    int64_t *velocity_milli_per_second, uint32_t elapsed_ms, uint16_t friction_per_second);
mora_innovation_result mora_spatial_scene_validate(const mora_spatial_zone *zones, uint32_t zone_count);
mora_innovation_result mora_peer_offer_admit(const mora_peer_offer *offer, uint64_t now_ms,
    uint64_t allowed_capabilities, bool explicitly_trusted);
mora_innovation_result mora_context_validate(const mora_context_item *items, uint32_t item_count);
mora_innovation_result mora_sleep_transition_validate(mora_sleep_profile current_profile,
    mora_sleep_profile next_profile, bool user_initiated);
mora_innovation_result mora_chameleon_profile_validate(mora_chameleon_profile profile);

#ifdef __cplusplus
}
#endif
#endif
