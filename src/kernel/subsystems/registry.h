#ifndef DAK_KERNEL_SUBSYSTEM_REGISTRY_H
#define DAK_KERNEL_SUBSYSTEM_REGISTRY_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_KERNEL_SUBSYSTEM_COUNT 55u

typedef enum dak_kernel_subsystem_id {
    DAK_KSUB_FIRMWARE_BOOT_ROM = 1,
    DAK_KSUB_FIRST_STAGE_BOOTLOADER = 2,
    DAK_KSUB_EARLY_CONSOLE = 3,
    DAK_KSUB_CPU_TOPOLOGY_FEATURES = 4,
    DAK_KSUB_INTERRUPT_EXCEPTION_TABLES = 5,
    DAK_KSUB_PHYSICAL_PAGE_ALLOCATOR = 6,
    DAK_KSUB_VIRTUAL_MEMORY_MANAGER = 7,
    DAK_KSUB_KERNEL_SLAB_POOL = 8,
    DAK_KSUB_USERSPACE_HEAP_ARENA = 9,
    DAK_KSUB_PAGE_FAULT_COW = 10,
    DAK_KSUB_CONTEXT_SWITCHER = 11,
    DAK_KSUB_TASK_SCHEDULER = 12,
    DAK_KSUB_SMP_IPI_COORDINATOR = 13,
    DAK_KSUB_TIMER_CLOCKSOURCE = 14,
    DAK_KSUB_IDLE_POWER_GOVERNOR = 15,
    DAK_KSUB_SPINLOCK_FAMILY = 16,
    DAK_KSUB_SLEEP_PRIMITIVES = 17,
    DAK_KSUB_ATOMIC_LOCKFREE = 18,
    DAK_KSUB_IPC_TRANSPORT = 19,
    DAK_KSUB_ASYNC_NOTIFICATION = 20,
    DAK_KSUB_PRIVILEGE_RING_CONTROLLER = 21,
    DAK_KSUB_PROCESS_ADDRESS_ISOLATION = 22,
    DAK_KSUB_CAPABILITY_ACL_CHECKER = 23,
    DAK_KSUB_CREDENTIALS_SESSION_MANAGER = 24,
    DAK_KSUB_BOUNDS_OVERFLOW_GUARD = 25,
    DAK_KSUB_SYSCALL_DISPATCHER = 26,
    DAK_KSUB_ABI_CALLING_CONVENTION = 27,
    DAK_KSUB_LOADER_DYNAMIC_LINKER = 28,
    DAK_KSUB_EXECUTABLE_FORMAT_PARSER = 29,
    DAK_KSUB_VDSO_FAST_PATH = 30,
    DAK_KSUB_BUS_ENUMERATOR = 31,
    DAK_KSUB_DEVICE_MODEL_LIFECYCLE = 32,
    DAK_KSUB_DMA_IOMMU_MAPPER = 33,
    DAK_KSUB_IRQ_CONTROLLER_DRIVER = 34,
    DAK_KSUB_FIRMWARE_MICROCODE_LOADER = 35,
    DAK_KSUB_BLOCK_IO_LAYER = 36,
    DAK_KSUB_VIRTUAL_FILESYSTEM = 37,
    DAK_KSUB_FILESYSTEM_DRIVER = 38,
    DAK_KSUB_PAGE_BUFFER_CACHE = 39,
    DAK_KSUB_JOURNAL_ROLLBACK_SNAPSHOT = 40,
    DAK_KSUB_PACKET_BUFFER_MANAGER = 41,
    DAK_KSUB_NIC_LINK_DRIVER = 42,
    DAK_KSUB_PROTOCOL_STACK = 43,
    DAK_KSUB_SOCKET_ENDPOINTS = 44,
    DAK_KSUB_DNS_RESOLUTION = 45,
    DAK_KSUB_HID_INPUT_EVENTS = 46,
    DAK_KSUB_FRAMEBUFFER_MODESET = 47,
    DAK_KSUB_COMPOSITOR_SURFACES = 48,
    DAK_KSUB_AUDIO_PCM_DMA = 49,
    DAK_KSUB_FONT_GLYPH_RASTERIZER = 50,
    DAK_KSUB_INIT_SERVICE_SUPERVISOR = 51,
    DAK_KSUB_PANIC_CRASH_RECORDER = 52,
    DAK_KSUB_TELEMETRY_RING_LOGGER = 53,
    DAK_KSUB_WATCHDOG_DEADLOCK_DETECTOR = 54,
    DAK_KSUB_UPDATE_EPOCH_SWITCH = 55
} dak_kernel_subsystem_id;

typedef enum dak_kernel_subsystem_state {
    DAK_KERNEL_SUBSYSTEM_DECLARED = 0,
    DAK_KERNEL_SUBSYSTEM_STARTING = 1,
    DAK_KERNEL_SUBSYSTEM_READY = 2,
    DAK_KERNEL_SUBSYSTEM_DEGRADED = 3,
    DAK_KERNEL_SUBSYSTEM_FAILED = 4
} dak_kernel_subsystem_state;

typedef enum dak_kernel_subsystem_status {
    DAK_KERNEL_SUBSYSTEM_OK = 0,
    DAK_KERNEL_SUBSYSTEM_INVALID_ARGUMENT = -1,
    DAK_KERNEL_SUBSYSTEM_INVALID_ID = -2,
    DAK_KERNEL_SUBSYSTEM_INVALID_STATE = -3,
    DAK_KERNEL_SUBSYSTEM_INVALID_TRANSITION = -4
} dak_kernel_subsystem_status;

/*
 * Fixed-capacity, allocation-free runtime readiness table. Bootstrap is
 * single-writer; after SMP startup the owner must serialize all transitions.
 */
typedef struct dak_kernel_subsystem_registry {
    uint8_t states[DAK_KERNEL_SUBSYSTEM_COUNT];
} dak_kernel_subsystem_registry;

void dak_kernel_subsystem_registry_init(
    dak_kernel_subsystem_registry *registry
);

dak_kernel_subsystem_status dak_kernel_subsystem_registry_transition(
    dak_kernel_subsystem_registry *registry,
    uint16_t subsystem_id,
    dak_kernel_subsystem_state next_state
);

dak_kernel_subsystem_status dak_kernel_subsystem_registry_get(
    const dak_kernel_subsystem_registry *registry,
    uint16_t subsystem_id,
    dak_kernel_subsystem_state *state
);

size_t dak_kernel_subsystem_registry_count(
    const dak_kernel_subsystem_registry *registry,
    dak_kernel_subsystem_state state
);

#ifdef __cplusplus
}
#endif

#endif
