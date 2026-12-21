#ifndef DAK_GAME_INPUT_ROUTER_H
#define DAK_GAME_INPUT_ROUTER_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_GAME_INPUT_ABI_VERSION 1u
#define DAK_GAME_INPUT_MAX_DEVICES 32u
#define DAK_GAME_INPUT_MAX_BINDINGS 256u

typedef enum {
    DAK_GAME_INPUT_OK = 0,
    DAK_GAME_INPUT_INVALID_ARGUMENT = 1,
    DAK_GAME_INPUT_CAPACITY_EXCEEDED = 2,
    DAK_GAME_INPUT_STALE_DEVICE = 3,
    DAK_GAME_INPUT_DUPLICATE_DEVICE = 4,
    DAK_GAME_INPUT_QUEUE_EMPTY = 5,
    DAK_GAME_INPUT_BACKPRESSURE = 6,
    DAK_GAME_INPUT_SEQUENCE_EXHAUSTED = 7,
    DAK_GAME_INPUT_TIMESTAMP_REGRESSION = 8,
    DAK_GAME_INPUT_UNMAPPED = 9
} DakGameInputStatus;

typedef enum {
    DAK_GAME_INPUT_BUTTON = 1,
    DAK_GAME_INPUT_AXIS = 2
} DakGameInputKind;

typedef struct {
    uint32_t index;
    uint32_t generation;
} DakGameInputDeviceHandle;

typedef struct {
    uint64_t provider_device_id;
    uint32_t controller_profile_id;
    uint32_t generation;
    uint32_t active;
    uint32_t retired;
    uint64_t last_timestamp_ns;
    uint32_t timestamp_initialized;
    uint32_t reserved;
} DakGameInputDeviceSlot;

typedef struct {
    uint32_t controller_profile_id;
    uint32_t input_code;
    uint32_t action_id;
    uint32_t kind;
    int16_t deadzone_q15;
    int16_t scale_q15;
} DakGameInputBinding;

typedef struct {
    uint64_t sequence;
    uint64_t timestamp_ns;
    DakGameInputDeviceHandle device;
    uint32_t action_id;
    uint32_t kind;
    int16_t value_q15;
    uint16_t reserved;
} DakGameActionEvent;

typedef struct {
    DakGameInputDeviceSlot *devices;
    DakGameInputBinding *bindings;
    DakGameActionEvent *events;
    uint32_t device_capacity;
    uint32_t binding_capacity;
    uint32_t binding_count;
    size_t event_capacity;
    size_t event_head;
    size_t event_count;
    uint64_t next_sequence;
    uint32_t initialized;
    uint32_t reserved;
} DakGameInputRouter;

DakGameInputStatus dak_game_input_router_init(
    DakGameInputRouter *router,
    DakGameInputDeviceSlot *devices,
    uint32_t device_capacity,
    DakGameInputBinding *bindings,
    uint32_t binding_capacity,
    DakGameActionEvent *events,
    size_t event_capacity
);
DakGameInputStatus dak_game_input_device_connect(
    DakGameInputRouter *router,
    uint64_t provider_device_id,
    uint32_t controller_profile_id,
    DakGameInputDeviceHandle *handle_out
);
DakGameInputStatus dak_game_input_device_disconnect(
    DakGameInputRouter *router,
    DakGameInputDeviceHandle handle
);
DakGameInputStatus dak_game_input_bind(
    DakGameInputRouter *router,
    const DakGameInputBinding *binding
);
DakGameInputStatus dak_game_input_route(
    DakGameInputRouter *router,
    DakGameInputDeviceHandle device,
    uint32_t kind,
    uint32_t input_code,
    int32_t value,
    uint64_t timestamp_ns
);
DakGameInputStatus dak_game_input_pop(
    DakGameInputRouter *router,
    DakGameActionEvent *event_out
);
const char *dak_game_input_status_name(DakGameInputStatus status);

#ifdef __cplusplus
}
#endif

#endif
