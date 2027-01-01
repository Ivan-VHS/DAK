#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdnoreturn.h>

#include "../../../include/duck/limine_abi.h"

#include "duck_cpu.h"
#include "serial.h"
#include "initramfs.h"
#include "security_api.h"
#include "firewall_system.h"
#include "bav_kernel_broker.h"
#include "bav_file_guard.h"
#include "bav_file_events.h"
#include "cycle_sentinel.h"
#include "boot_trace.h"
#include "device_registry.h"
#include "pci_runtime.h"
#include "hw_resource_runtime.h"
#include "firmware_runtime.h"
#include "service_registry.h"
#include "desktop_services.h"
#include "system_services.h"
#include "limine_memory.h"
#include "duckos/kernel.h"
#include "../../../kernel/core/desktop_core.h"
#include "../../../foundation/resource_governor.h"

_Static_assert(DUCKOS_PROCESS_READY == DUCK_NATIVE_PROCESS_READY, "process ready ABI drift");
_Static_assert(DUCKOS_PROCESS_RUNNING == DUCK_NATIVE_PROCESS_RUNNING, "process running ABI drift");
_Static_assert(DUCKOS_PROCESS_BLOCKED == DUCK_NATIVE_PROCESS_BLOCKED, "process blocked ABI drift");
_Static_assert(DUCKOS_PROCESS_ZOMBIE == DUCK_NATIVE_PROCESS_ZOMBIE, "process zombie ABI drift");

__attribute__((used, section(".limine_requests")))
static volatile uint64_t limine_base_revision[] = LIMINE_BASE_REVISION(6);

__attribute__((used, section(".limine_requests_start")))
static volatile uint64_t limine_requests_start[] = LIMINE_REQUESTS_START_MARKER;

__attribute__((used, section(".limine_requests")))
static volatile struct limine_framebuffer_request framebuffer_request = {
    .id = LIMINE_FRAMEBUFFER_REQUEST_ID,
    .revision = 0
};

__attribute__((used, section(".limine_requests")))
static volatile struct limine_memmap_request memmap_request = {
    .id = LIMINE_MEMMAP_REQUEST_ID,
    .revision = 0
};

__attribute__((used, section(".limine_requests")))
static volatile struct limine_hhdm_request hhdm_request = {
    .id = LIMINE_HHDM_REQUEST_ID,
    .revision = 0
};

__attribute__((used, section(".limine_requests")))
static volatile struct limine_bootloader_info_request bootloader_request = {
    .id = LIMINE_BOOTLOADER_INFO_REQUEST_ID,
    .revision = 0
};

__attribute__((used, section(".limine_requests")))
static volatile struct limine_rsdp_request rsdp_request = {
    .id = LIMINE_RSDP_REQUEST_ID,
    .revision = 0
};

static volatile struct limine_module_request module_request = {
    .id = LIMINE_MODULE_REQUEST_ID,
    .revision = 0
};

__attribute__((used, section(".limine_requests_end")))
static volatile uint64_t limine_requests_end[] = LIMINE_REQUESTS_END_MARKER;

static dak_cycle_sentinel cycle_sentinel;
static dak_capability_ledger bav_capability_ledger;
static dak_bav_kernel_broker bav_kernel_broker;
static dak_bav_bundle_state bav_bundle_state;
static dak_bav_file_guard bav_file_guard;
static dak_bav_file_event_ring bav_file_event_ring;
static uint64_t cycle_sentinel_logical_tick;
static duck_boot_trace boot_trace;
static duck_device_registry device_registry;
static DakDesktopCore desktop_core;
static DakDesktopRegistry desktop_services;
static DuckNativeServiceContext native_services_context;
static DuckNativeProcessSnapshot native_process_snapshot[DUCK_NATIVE_PROCESS_SNAPSHOT_CAPACITY];
static duck_service_registry kernel_service_registry;
static duck_native_pci_runtime pci_runtime;
static duck_native_firmware_runtime firmware_runtime;
static duck_native_hw_resource_runtime hardware_resources;

static void record_boot(
    const char *stage,
    duck_boot_state state,
    duck_boot_level level,
    uint64_t timestamp,
    const char *detail
)
{
    const duck_boot_code status = duck_boot_trace_record(
        &boot_trace, stage, state, level, timestamp, detail
    );
    if (status != DUCK_BOOT_OK) {
        serial_write("[boot-trace] event rejected: ");
        serial_write(duck_boot_code_name(status));
        serial_write("\n");
    }
}

static noreturn void halt_forever(void)
{
    __asm__ volatile ("cli");
    for (;;) __asm__ volatile ("hlt");
}

static void report_cpu_identity(void)
{
    duck_cpu_info info;
    const duck_cpu_status status = duck_cpu_probe(&info);
    if (status != DUCK_CPU_OK) {
        serial_write("[cpu] CPUID unavailable: ");
        serial_write(duck_cpu_status_name(status));
        serial_write("\n");
        return;
    }

    serial_write("[cpu] vendor: ");
    serial_write(info.vendor);
    serial_write("; family/model/stepping: ");
    serial_write_dec(info.family);
    serial_write("/");
    serial_write_dec(info.model);
    serial_write("/");
    serial_write_dec(info.stepping);
    serial_write("\n");
    serial_write("[cpu] CPUID capability snapshot captured; OS-managed feature enablement remains separate\n");
}

static void record_boot(
    const char *stage,
    duck_boot_state state,
    duck_boot_level level,
    uint64_t timestamp,
    const char *detail
)
{
    const duck_boot_code status = duck_boot_trace_record(
        &boot_trace, stage, state, level, timestamp, detail
    );
    if (status != DUCK_BOOT_OK) {
        serial_write("[boot-trace] event rejected: ");
        serial_write(duck_boot_code_name(status));
        serial_write("\n");
    }
}

static void cycle_sentinel_record(uint64_t subject_id, uint32_t event_code, uint32_t impact)
{
    dak_cycle_assessment assessment;
    if (cycle_sentinel_logical_tick == UINT64_MAX) {
        serial_write("[cycle-sentinel] logical event counter exhausted\n");
        return;
    }
    ++cycle_sentinel_logical_tick;
    const dak_cycle_status status = dak_cycle_sentinel_record(
        &cycle_sentinel, cycle_sentinel_logical_tick, subject_id, event_code, impact
    );

    if (status != DAK_CYCLE_STATUS_OK) {
        serial_write("[cycle-sentinel] event rejected; evidence state preserved\n");
        return;
    }
    if (dak_cycle_sentinel_assess(&cycle_sentinel, &assessment) != DAK_CYCLE_STATUS_OK) {
        serial_write("[cycle-sentinel] assessment unavailable\n");
        return;
    }

    if (assessment.recommendation == DAK_CYCLE_RECOMMEND_REVIEW) {
        serial_write("[cycle-sentinel] operator review recommended; no action taken\n");
    } else if (assessment.recommendation == DAK_CYCLE_RECOMMEND_CONTAINMENT) {
        serial_write("[cycle-sentinel] human-reviewed containment recommended; no action taken\n");
    }
}


static void refresh_process_snapshot(void)
{
    size_t count = duckos_process_count();
    if (count > DUCK_NATIVE_PROCESS_SNAPSHOT_CAPACITY)
        count = DUCK_NATIVE_PROCESS_SNAPSHOT_CAPACITY;
    native_services_context.process_count = duckos_process_count();
    native_services_context.process_current_id = duckos_process_current_id();
    native_services_context.process_snapshot_count = count;
    native_services_context.process_snapshot = native_process_snapshot;
    native_services_context.process_ready_count =
        duckos_process_state_count(DUCKOS_PROCESS_READY);
    native_services_context.process_running_count =
        duckos_process_state_count(DUCKOS_PROCESS_RUNNING);
    native_services_context.process_blocked_count =
        duckos_process_state_count(DUCKOS_PROCESS_BLOCKED);
    native_services_context.process_zombie_count =
        duckos_process_state_count(DUCKOS_PROCESS_ZOMBIE);
    native_services_context.process_table_ready = 1u;
    for (size_t index = 0u; index < count; ++index) {
        DuckOsProcessInfo info;
        if (!duckos_process_info_at(index, &info)) continue;
        native_process_snapshot[index].id = info.id;
        native_process_snapshot[index].parent_id = info.parent_id;
        native_process_snapshot[index].state = (uint32_t)info.state;
        native_process_snapshot[index].exit_code = info.exit_code;
        native_process_snapshot[index].reserved = 0u;
        size_t name_length = 0u;
        while (name_length + 1u < DUCK_NATIVE_PROCESS_NAME_CAPACITY &&
               info.name[name_length] != '\0') {
            native_process_snapshot[index].name[name_length] = info.name[name_length];
            ++name_length;
        }
        native_process_snapshot[index].name[name_length] = '\0';
        while (name_length + 1u < DUCK_NATIVE_PROCESS_NAME_CAPACITY) {
            ++name_length;
            native_process_snapshot[index].name[name_length] = '\0';
        }
    }
}

static void bav_process_exit_revoke(uint64_t process_id, uint64_t generation)
{
    const dak_capability_principal principal = {process_id, generation};
    const dak_bav_broker_status status = dak_bav_broker_revoke_process(
        &bav_kernel_broker, principal, 2u);
    if (status == DAK_BAV_BROKER_OK)
        serial_write("[BAV] process firewall capability revoked on process exit\\n");
}

static void native_init_process(void *argument)
{
    static const char path[] = "/init.txt";
    char buffer[128];
    (void)argument;
    refresh_process_snapshot();
    DuckNativeServiceRequest process_request = {0};
    DuckNativeServiceResponse process_response = {0};
    process_request.abi_version = DUCK_NATIVE_SERVICE_ABI_VERSION;
    process_request.service_id = 38u;
    process_request.principal_id = 1u;
    process_request.principal_generation = 1u;
    process_request.action = DUCK_NATIVE_ACTION_QUERY;
    process_request.capabilities = DUCK_NATIVE_CAP_OBSERVE(DUCK_NATIVE_GROUP_PROCESS);
    if (duck_native_service_call(&native_services_context, &process_request,
                                 &process_response) == DUCK_NATIVE_STATUS_OK) {
        serial_write("[process] native process-tree snapshot entries=");
        serial_write_dec(process_response.value0);
        serial_write("\\n");
    }
    serial_write("[process] init task entered; opening VFS /init.txt\\n");
    const int64_t descriptor = duckos_vfs_open(path, 0u);
    if (descriptor < 0) {
        serial_write("[process] VFS open failed\\n");
        return;
    }
    const int64_t count = duckos_vfs_read(descriptor, buffer, sizeof(buffer) - 1u);
    if (count > 0 && (uint64_t)count < sizeof(buffer)) {
        buffer[(size_t)count] = '\0';
        (void)duckos_vfs_write(1, buffer, (uint64_t)count);
    }
    (void)duckos_vfs_close(descriptor);
    serial_write("[process] init task yielding to cooperative scheduler\\n");
    duckos_process_yield();
}

static void draw_boot_screen(void)
{
    const DakMoraVisualProfile *theme = dak_mora_visual_profile_default();
    struct limine_framebuffer *fb;
    volatile uint32_t *pixels;
    uint64_t stride;
    uint64_t stripe_height;
    uint64_t y;

    if (framebuffer_request.response == NULL
        || framebuffer_request.response->framebuffer_count == 0U
        || framebuffer_request.response->framebuffers == NULL) {
        serial_write("[video] no framebuffer supplied\n");
        return;
    }

    fb = framebuffer_request.response->framebuffers[0];
    if (fb == NULL || fb->memory_model != LIMINE_FRAMEBUFFER_RGB
        || fb->bpp != 32U || fb->address == NULL
        || fb->width < 320U || fb->width > 16384U
        || fb->height < 200U || fb->height > 16384U
        || fb->pitch < fb->width * sizeof(uint32_t)
        || (fb->pitch & UINT64_C(3)) != 0U
        || fb->red_mask_size == 0U || fb->red_mask_size > 8U
        || fb->green_mask_size == 0U || fb->green_mask_size > 8U
        || fb->blue_mask_size == 0U || fb->blue_mask_size > 8U
        || fb->red_mask_shift + fb->red_mask_size > 32U
        || fb->green_mask_shift + fb->green_mask_size > 32U
        || fb->blue_mask_shift + fb->blue_mask_size > 32U) {
        serial_write("[video] unsupported framebuffer layout\n");
        return;
    }

    if (dak_mora_visual_profile_validate(theme) != 0U) {
        serial_write("[video] MORA visual profile rejected; framebuffer left untouched\n");
        return;
    }

    pixels = fb->address;
    stride = fb->pitch / sizeof(uint32_t);
    stripe_height = fb->height / UINT64_C(240);
    if (stripe_height < 3U) stripe_height = 3U;

    for (y = 0U; y < fb->height; ++y) {
        uint64_t x;
        const uint32_t gradient_step = (uint32_t)((y * UINT64_C(100)) /
                                                  (fb->height - UINT64_C(1)));
        const uint32_t row_color = dak_mora_visual_blend(
            theme->canvas, theme->page, (uint8_t)gradient_step
        );
        for (x = 0U; x < fb->width; ++x) {
            uint32_t color = row_color;

            if (y < stripe_height) {
                color = theme->accent_strong;
            } else if (y == stripe_height + 2U && x < fb->width / UINT64_C(4)) {
                color = theme->accent;
            }

            pixels[y * stride + x] = framebuffer_pack_color(fb, color);
        }
    }

    serial_write("[video] MORA 2027 native boot appearance painted from shared profile\n");
}

static void initialize_desktop_state(void)
{
    DakDesktopBounds bounds = {0, 0, 1024U, 768U};
    const DakMoraVisualProfile *theme = dak_mora_visual_profile_default();
    if (dak_mora_visual_profile_validate(theme) != 0U) {
        serial_write("[desktop-core] MORA visual profile validation failed\n");
    } else {
        serial_write("[desktop-core] MORA semantic palette, geometry and material limits validated\n");
    }


    if (framebuffer_request.response != NULL &&
        framebuffer_request.response->framebuffer_count > 0U &&
        framebuffer_request.response->framebuffers != NULL) {
        const struct limine_framebuffer *fb =
            framebuffer_request.response->framebuffers[0];
        if (fb != NULL && fb->width >= 320U && fb->width <= 16384U &&
            fb->height >= 200U && fb->height <= 16384U) {
            width = (uint32_t)fb->width;
            height = (uint32_t)fb->height;
        }
    }

    if (dak_desktop_core_init(&desktop_core, 1U, 1U, 4U, &bounds) !=
        DAK_DESKTOP_OK) {
        serial_write("[desktop-core] state initialization failed\n");
        return;
    }

    serial_write("[desktop-core] bounded window/workspace/session/notification state initialized\n");
    serial_write("[desktop-core] compositor, input routing and user session providers are not connected\n");
}

static void initialize_desktop_state(void)
{
    DakDesktopBounds bounds = {0, 0, 1024U, 768U};

    if (framebuffer_request.response != NULL &&
        framebuffer_request.response->framebuffer_count > 0U &&
        framebuffer_request.response->framebuffers != NULL) {
        const struct limine_framebuffer *fb =
            framebuffer_request.response->framebuffers[0];
        if (fb != NULL && fb->width >= 320U && fb->width <= 16384U &&
            fb->height >= 200U && fb->height <= 16384U) {
            bounds.width = (uint32_t)fb->width;
            bounds.height = (uint32_t)fb->height;
        }
    }

    if (dak_desktop_core_init(&desktop_core, 1U, 1U, 4U, &bounds) !=
        DAK_DESKTOP_OK) {
        serial_write("[desktop-core] state initialization failed\\n");
        return;
    }

    serial_write("[desktop-core] bounded window/workspace/session/notification state initialized\\n");
    serial_write("[desktop-core] compositor, input routing and user session providers are not connected\\n");
}

static uint64_t report_memory_map(void)
{
    if (memmap_request.response == NULL ||
        memmap_request.response->entries == NULL) {
        serial_write("[memory] memory map unavailable\n");
        return 0U;
    }
    if (duckos_limine_map_validate(memmap_request.response) != DUCKOS_LIMINE_MAP_OK) {
        serial_write("[memory] malformed, overlapping or oversized Limine map rejected\n");
        return 0U;
    }

    const struct limine_memmap_response *map = memmap_request.response;
    uint64_t usable_bytes = 0U;
    serial_write("[memory] entries: ");
    serial_write_dec(map->entry_count);
    serial_write("\n");

    for (uint64_t i = 0U; i < map->entry_count; ++i) {
        const struct limine_memmap_entry *entry = map->entries[i];
        if (entry != NULL && entry->type == LIMINE_MEMMAP_USABLE &&
            UINT64_MAX - usable_bytes >= entry->length)
            usable_bytes += entry->length;
    }

    serial_write("[memory] usable bytes: ");
    serial_write_dec(usable_bytes);
    serial_write("\n");
    return usable_bytes;
}

static void initialize_resource_governor(uint64_t usable_memory_bytes)
{
    static DakResourceGovernor governor;
    DakResourceSample sample;
    DakResourceDecision decision;

    /* Initialize every field explicitly: this image has no hosted C runtime. */
    sample.observed_at_ns = 0U;
    sample.metrics_present = 0U;
    sample.known_subsystems = 0U;
    sample.present_subsystems = 0U;
    sample.memory_total_bytes = 0U;
    sample.memory_available_bytes = 0U;
    sample.memory_psi_some_bps = 0U;
    sample.memory_psi_full_bps = 0U;
    sample.cpu_utilization_bps = 0U;
    sample.cpu_psi_some_bps = 0U;
    sample.io_psi_some_bps = 0U;
    sample.io_psi_full_bps = 0U;
    sample.online_cpu_count = 0U;
    sample.runnable_threads = 0U;
    sample.temperature_millicelsius = 0;
    sample.thermal_limit_millicelsius = 0;
    sample.battery_percent = 0U;

    const DakResourceStatus init_status = dak_resource_governor_init(&governor, NULL);
    if (init_status != DAK_RESOURCE_OK) {
        serial_write("[resource] policy initialization failed: ");
        serial_write(dak_resource_status_name(init_status));
        serial_write("\n");
        return;
    }

    if (usable_memory_bytes != 0U) {
        sample.metrics_present = DAK_METRIC_MEMORY_CAPACITY;
        sample.memory_total_bytes = usable_memory_bytes;
    }

    /* These providers are not implemented by the current Stage 1 kernel. */
    sample.known_subsystems =
        DAK_SUBSYSTEM_STORAGE | DAK_SUBSYSTEM_NETWORK | DAK_SUBSYSTEM_GPU |
        DAK_SUBSYSTEM_SWAP | DAK_SUBSYSTEM_RTC | DAK_SUBSYSTEM_MONOTONIC_CLOCK |
        DAK_SUBSYSTEM_SERVICE_SUPERVISOR;
    /* Leave virtualization unknown until CPUID and a qualified adapter probe it. */

    sample.known_subsystems |= DAK_SUBSYSTEM_DISPLAY;
    if (framebuffer_request.response != NULL) {
        if (framebuffer_request.response->framebuffer_count != 0U &&
            framebuffer_request.response->framebuffers != NULL &&
            framebuffer_request.response->framebuffers[0] != NULL)
            sample.present_subsystems |= DAK_SUBSYSTEM_DISPLAY;
    }

    const DakResourceStatus status =
        dak_resource_governor_evaluate(&governor, &sample, &decision);
    if (status != DAK_RESOURCE_OK) {
        serial_write("[resource] boot sample rejected: ");
        serial_write(dak_resource_status_name(status));
        serial_write("\n");
        return;
    }

    serial_write("[resource] adaptive policy core initialized; device enforcement pending\n");
    if (usable_memory_bytes != 0U) {
        serial_write("[resource] RAM watermarks min/low/high: ");
        serial_write_dec(decision.memory_min_bytes);
        serial_write("/");
        serial_write_dec(decision.memory_low_bytes);
        serial_write("/");
        serial_write_dec(decision.memory_high_bytes);
        serial_write(" bytes (bootloader usable-memory capacity)\n");
    }

    if ((decision.actions & DAK_ACTION_BOUNDED_RAM_LOGS) != 0U)
        serial_write("[resource] policy: bounded RAM logs; persistent storage unavailable\n");
    if ((decision.actions & DAK_ACTION_NO_SWAP_PAGEOUT) != 0U)
        serial_write("[resource] policy: no swap page-out; reclaim/compression/containment path\n");
    if ((decision.actions & DAK_ACTION_LOCAL_IPC_ONLY) != 0U)
        serial_write("[resource] policy: local IPC and bounded store-and-forward queues\n");
    if ((decision.actions & DAK_ACTION_DEFER_WALLCLOCK_TASKS) != 0U)
        serial_write("[resource] policy: defer wall-clock tasks until a trusted clock exists\n");
    if ((decision.actions & DAK_ACTION_ON_DEMAND_SERVICES) != 0U)
        serial_write("[resource] policy: services must be activated on demand\n");
    if ((decision.actions & DAK_ACTION_SOFTWARE_RENDER) != 0U)
        serial_write("[resource] policy: software rendering fallback selected\n");
    if ((decision.actions & DAK_ACTION_SOFTWARE_ISOLATION) != 0U)
        serial_write("[resource] policy: software isolation fallback selected\n");
}

_Noreturn void kmain(void)
{
    uint64_t trace_time = 1u;
    uint64_t usable_memory_bytes;
    serial_init();
    report_cpu_identity();
    duck_boot_trace_init(&boot_trace);
    duck_device_registry_init(&device_registry);
    duck_service_registry_init(&kernel_service_registry);
    native_services_context.boot_trace = &boot_trace;
    native_services_context.devices = &device_registry;
    native_services_context.cpu_online_count = 1u;
    native_services_context.cpu_topology_complete = 0u;
    native_services_context.uptime_ticks_valid = 0u;
    if (dak_desktop_registry_init(&desktop_services) != DAK_DESKTOP_STATUS_OK) {
        serial_write("[desktop] native feature registry initialization failed\n");
        halt_forever();
    }
    if (!duck_native_service_catalog_valid()) {
        serial_write("[native-services] 563-entry kernel service catalog is invalid\n");
        halt_forever();
    }
    serial_write("[native-services] stable kernel service IDs: ");
    serial_write_dec(duck_native_service_count());
    serial_write("; built-in query handlers: ");
    serial_write_dec(duck_native_service_implemented_count());
    serial_write("\n");
    record_boot("kernel", DUCK_BOOT_STARTED, DUCK_BOOT_INFO, trace_time++,
                "early kernel entry reached");

    duckos_kernel_security_init();
    const dak_net_firewall_status bav_firewall_status = dak_net_firewall_system_init();
    if (bav_firewall_status == DAK_NET_FIREWALL_OK) {
        const dak_capability_principal bav_authority = {UINT64_MAX, 1u};
        const dak_capability_status ledger_status = dak_capability_ledger_init(
            &bav_capability_ledger, 1u, bav_authority, NULL);
        serial_write("[BAV] kernel IPv4 firewall policy core initialised; live NIC datapath pending\n");
        if (ledger_status == DAK_CAPABILITY_OK &&
            dak_bav_broker_init(&bav_kernel_broker, &bav_capability_ledger,
                bav_authority, 1u) == DAK_BAV_BROKER_OK) {
            duckos_process_set_exit_hook(bav_process_exit_revoke);
            serial_write("[BAV] process-owned firewall capability broker ready; process-exit revocation active; IPC transport pending\n");
        } else {
            serial_write("[BAV] process-owned firewall capability broker unavailable\n");
        }
    } else {
        serial_write("[BAV] kernel firewall policy initialisation failed; policy unavailable\n");
    }
    native_services_context.security_ready = (uint32_t)duckos_kernel_security_is_ready();
    native_services_context.security_event_count = duckos_kernel_security_event_count();
    serial_write("\nDAK kernel bring-up\n");
    if (dak_cycle_sentinel_init(&cycle_sentinel) == DAK_CYCLE_STATUS_OK) {
        cycle_sentinel_record(0u, DAK_CYCLE_EVENT_BOOT, 0u);
        serial_write("[cycle-sentinel] passive bounded journal initialized\n");
    } else {
        serial_write("[cycle-sentinel] initialization failed; no policy decisions available\n");
    }
    serial_write("\nDAK kernel bring-up\n");
    if (dak_cycle_sentinel_init(&cycle_sentinel) == DAK_CYCLE_STATUS_OK) {
        cycle_sentinel_record(0u, DAK_CYCLE_EVENT_BOOT, 0u);
        serial_write("[cycle-sentinel] passive bounded journal initialized\n");
    } else {
        serial_write("[cycle-sentinel] initialization failed; no policy decisions available\n");
    }
    serial_write("\nDuckOS kernel bring-up\n");
    serial_write("[security] native BAV event/risk core initialised; sensor hooks pending\n");
    serial_write("----------------------\n");

    record_boot("limine", DUCK_BOOT_STARTED, DUCK_BOOT_INFO, trace_time++,
                "checking Limine base protocol revision");
    if (!LIMINE_BASE_REVISION_SUPPORTED(limine_base_revision)) {
        serial_write("[boot] unsupported Limine base revision\n");
        cycle_sentinel_record(1u, DAK_CYCLE_EVENT_INTEGRITY_FAILURE, 1000u);
        halt_forever();
    }
    serial_write("[desktop] Reaper kernel router v1 ready; feature IDs: ");
    serial_write_dec(dak_desktop_feature_count());
    serial_write("; registered native providers: ");
    serial_write_dec(dak_desktop_registry_provider_count(&desktop_services));
    serial_write("\n");

    if (!LIMINE_BASE_REVISION_SUPPORTED(limine_base_revision)) {
        serial_write("[boot] unsupported Limine base revision\n");
        record_boot("limine", DUCK_BOOT_FAILED, DUCK_BOOT_FATAL, trace_time++,
                    "unsupported base revision");
        record_boot("kernel", DUCK_BOOT_FAILED, DUCK_BOOT_FATAL, trace_time++,
                    "boot halted before platform initialization");
        halt_forever();
    }
    serial_write("[boot] Limine protocol revision accepted\n");
    record_boot("limine", DUCK_BOOT_COMPLETED, DUCK_BOOT_INFO, trace_time++,
                "protocol revision accepted");

    if (bootloader_request.response != NULL) {
        serial_write("[boot] loader: ");
        serial_write(bootloader_request.response->name);
        serial_write(" ");
        serial_write(bootloader_request.response->version);
        serial_write("\n");
    }

    if (hhdm_request.response != NULL) {
        serial_write("[memory] HHDM offset: ");
        serial_write_hex(hhdm_request.response->offset);
        serial_write("\n");
        record_boot("hhdm", DUCK_BOOT_STARTED, DUCK_BOOT_INFO, trace_time++,
                    "higher-half direct map supplied");
        record_boot("hhdm", DUCK_BOOT_COMPLETED, DUCK_BOOT_INFO, trace_time++,
                    "HHDM offset captured");
    } else {
        record_boot("hhdm", DUCK_BOOT_SKIPPED, DUCK_BOOT_WARNING, trace_time++,
                    "bootloader did not supply an HHDM response");
    }

    record_boot("memory-map", DUCK_BOOT_STARTED, DUCK_BOOT_INFO, trace_time++,
                "reading physical memory map");
    const uint64_t usable_memory_bytes = report_memory_map();
    if (hhdm_request.response == NULL ||
        !duckos_memory_init_limine(memmap_request.response,
                                   hhdm_request.response->offset)) {
        serial_write("[memory] Limine-backed physical page allocator initialization failed\\n");
        halt_forever();
    }
    const duck_native_hw_resource_init_status hw_status =
        duck_native_hw_resources_init(&hardware_resources,
                                      hhdm_request.response->offset);
    if (hw_status == DUCK_NATIVE_HW_RESOURCES_OK) {
        serial_write("[hw-resources] uncached MMIO window ready; DMA/IRQ remain disabled\\n");
    } else {
        serial_write("[hw-resources] MMIO backend unavailable; hardware drivers stay unbound\\n");
    }
    DuckOsMemoryStats physical_stats = duckos_memory_stats();
    native_services_context.memory_total_pages = physical_stats.total_pages;
    native_services_context.memory_free_pages = physical_stats.free_pages;
    native_services_context.memory_used_pages = physical_stats.used_pages;
    native_services_context.memory_total_bytes =
        physical_stats.total_pages * DUCKOS_PAGE_SIZE;
    native_services_context.memory_available_bytes =
        physical_stats.free_pages * DUCKOS_PAGE_SIZE;
    native_services_context.memory_available_valid = 1u;
    initialize_resource_governor(physical_stats.total_pages * DUCKOS_PAGE_SIZE);
    if (memmap_request.response != NULL &&
        memmap_request.response->entries != NULL) {
        record_boot("memory-map", DUCK_BOOT_COMPLETED, DUCK_BOOT_INFO, trace_time++,
                    "memory map inspected");
    } else {
        record_boot("memory-map", DUCK_BOOT_FAILED, DUCK_BOOT_ERROR, trace_time++,
                    "memory map unavailable");
    }

    record_boot("acpi-firmware", DUCK_BOOT_STARTED, DUCK_BOOT_INFO, trace_time++,
                "checking Limine RSDP and parsing ACPI tables read-only");
    void *rsdp_address = rsdp_request.response != NULL
        ? rsdp_request.response->address : NULL;
    if (duck_native_firmware_discover(
            rsdp_address, memmap_request.response,
            hhdm_request.response->offset, &firmware_runtime)) {
        native_services_context.acpi_rsdp_valid = firmware_runtime.rsdp_valid;
        native_services_context.acpi_madt_valid = firmware_runtime.madt_valid;
        native_services_context.acpi_mcfg_valid = firmware_runtime.mcfg_valid;
        native_services_context.acpi_local_apic_address =
            firmware_runtime.madt.local_apic_address;
        native_services_context.acpi_mcfg_allocation_count =
            firmware_runtime.mcfg_count;
        native_services_context.acpi_processor_count =
            firmware_runtime.madt.processor_count;
        native_services_context.acpi_ioapic_count =
            firmware_runtime.madt.ioapic_count;
        native_services_context.acpi_interrupt_override_count =
            firmware_runtime.madt.override_count;
        serial_write("[acpi] RSDP ok; MADT=");
        serial_write(firmware_runtime.madt_valid ? "ok" : "unavailable");
        serial_write(", MCFG allocations=");
        serial_write_dec(firmware_runtime.mcfg_count);
        serial_write(", processors=");
        serial_write_dec(firmware_runtime.madt.processor_count);
        serial_write(", IOAPICs=");
        serial_write_dec(firmware_runtime.madt.ioapic_count);
        serial_write("\n");
        record_boot("acpi-firmware", DUCK_BOOT_COMPLETED, DUCK_BOOT_INFO,
                    trace_time++, "validated RSDP and parsed ACPI inventory");
    } else {
        record_boot("acpi-firmware", DUCK_BOOT_SKIPPED, DUCK_BOOT_WARNING,
                    trace_time++, "no safely mapped ACPI RSDP supplied");
    }

    record_boot("initramfs", DUCK_BOOT_STARTED, DUCK_BOOT_INFO, trace_time++,
                "checking boot archive presence");
    if (module_request.response != NULL) {
        const struct limine_module_response *modules = module_request.response;
        serial_write("[initramfs] boot modules: ");
        serial_write_dec(modules->module_count);
        serial_write("\n");

        if (modules->module_count > 0U && modules->modules != NULL &&
            modules->modules[0] != NULL) {
            const struct limine_file *archive = modules->modules[0];
            uint64_t entry_count = 0u;
            if (archive->address != NULL &&
                initramfs_validate(archive->address, archive->size, &entry_count)) {
                serial_write("[initramfs] newc archive validated; entries: ");
                serial_write_dec(entry_count);
                serial_write("\n");
                native_services_context.initramfs_validated = 1u;
                native_services_context.initramfs_entries = entry_count;
                native_services_context.initramfs_archive = archive->address;
                native_services_context.initramfs_archive_size = archive->size;
                record_boot("initramfs", DUCK_BOOT_COMPLETED, DUCK_BOOT_INFO,
                            trace_time++, "newc archive validated");
            } else {
                serial_write("[initramfs] first module is not a valid newc archive\n");
                cycle_sentinel_record(1u, DAK_CYCLE_EVENT_INTEGRITY_FAILURE, 1000u);
            }
        } else {
            serial_write("[initramfs] module list is empty\n");
            record_boot("initramfs", DUCK_BOOT_SKIPPED, DUCK_BOOT_WARNING,
                        trace_time++, "module response contains no modules");
        }
    } else {
        serial_write("[initramfs] no boot modules supplied\n");
        record_boot("initramfs", DUCK_BOOT_SKIPPED, DUCK_BOOT_WARNING,
                    trace_time++, "no initramfs module supplied");
    }

    dak_bav_bundle_state_init(&bav_bundle_state);
    if (dak_bav_file_guard_init(&bav_file_guard, &bav_bundle_state,
            DAK_BAV_FILE_GUARD_PROTECT, 65536u, 0u) == DAK_BAV_BUNDLE_OK) {
        dak_bav_file_event_ring_init(&bav_file_event_ring);
        dak_bav_file_guard_set_event_sink(&bav_file_guard,
            dak_bav_file_event_record, &bav_file_event_ring);
        duckos_vfs_set_bav_file_guard(&bav_file_guard);
        serial_write("[BAV] kernel VFS open/write admission hooks attached; signed bundle unavailable\n");
    } else {
        serial_write("[BAV] kernel VFS guard unavailable; execution admission must remain closed\n");
    }
    duckos_vfs_init();
    DuckOsVfsStats vfs_stats;
    duckos_vfs_get_stats(&vfs_stats);
    native_services_context.vfs_ready = 1u;
    native_services_context.vfs_node_count = vfs_stats.node_count;
    native_services_context.vfs_descriptor_count = vfs_stats.descriptor_count;
    native_services_context.vfs_used_bytes = vfs_stats.used_bytes;
    native_services_context.vfs_capacity_bytes = vfs_stats.capacity_bytes;
    native_services_context.vfs_empty_files = vfs_stats.empty_files;

    DuckOsHeapStats heap_stats = duckos_heap_stats();
    native_services_context.heap_ready = 1u;
    native_services_context.heap_allocations = heap_stats.allocations;
    native_services_context.heap_allocated_bytes = heap_stats.allocated_bytes;
    native_services_context.heap_peak_allocated_bytes = heap_stats.peak_allocated_bytes;

    duckos_process_init();
    DuckOsProcess *init_task = duckos_process_create("init", native_init_process, NULL);
    if (init_task == NULL) {
        serial_write("[process] failed to allocate native init task\\n");
        halt_forever();
    }
    native_services_context.process_table_ready = 1u;
    refresh_process_snapshot();

    native_services_context.framebuffer_state_known = 1u;
    native_services_context.framebuffer_present =
        framebuffer_request.response != NULL &&
        framebuffer_request.response->framebuffer_count > 0U &&
        framebuffer_request.response->framebuffers != NULL &&
        framebuffer_request.response->framebuffers[0] != NULL ? 1u : 0u;
    draw_boot_screen();
    initialize_desktop_state();

    record_boot("device-registry", DUCK_BOOT_STARTED, DUCK_BOOT_INFO, trace_time++,
                "fixed-capacity device registry initialized");
    dak_pci_config_ops pci_config_ops;
    if (firmware_runtime.mcfg_valid != 0u &&
        hardware_resources.page_tables_ready != 0u) {
        dak_pci_x86_64_config_ops_with_ecam(
            &pci_config_ops, &hardware_resources.page_tables,
            hhdm_request.response->offset,
            firmware_runtime.mcfg, firmware_runtime.mcfg_count
        );
        serial_write("[pci] using ACPI MCFG ECAM-first configuration access\\n");
    } else {
        dak_pci_x86_64_config_ops(&pci_config_ops);
        serial_write("[pci] using legacy PCI configuration mechanism #1\\n");
    }
    const duck_native_pci_status pci_status =
        duck_native_pci_runtime_init(&pci_runtime, &device_registry,
                                     &pci_config_ops,
                                     hardware_resources.mmio_ready != 0u
                                         ? &hardware_resources.mmio : NULL,
                                     &hardware_resources.dma);
    native_services_context.device_pci_scan_complete =
        pci_status == DUCK_NATIVE_PCI_OK ? 1u : 0u;
    native_services_context.device_enumeration_complete = 0u;
    native_services_context.pci_discovered_count = pci_runtime.binding.discovered;
    native_services_context.pci_bound_count = pci_runtime.binding.bound;
    native_services_context.pci_unbound_count = pci_runtime.binding.unbound;
    native_services_context.pci_failed_count = pci_runtime.binding.failed;
    native_services_context.pci_driver_count = pci_runtime.driver_registry.count;
    native_services_context.pci_scan_truncated =
        pci_runtime.truncated != 0u ? 1u : 0u;
    dak_net_firewall *bav_firewall = dak_net_firewall_system_get();
    if (bav_firewall != NULL &&
        duck_e1000_runtime_attach_firewall(&pci_runtime.e1000, bav_firewall)) {
        serial_write("[BAV] e1000 RX/TX firewall gates attached; DMA qualification determines hardware binding\\n");
    } else {
        serial_write("[BAV] e1000 firewall attachment failed; network path remains closed\\n");
    }
    native_services_context.xhci_controller_count = pci_runtime.xhci.count;
    native_services_context.xhci_halted_count = 0u;
    for (size_t xhci_index = 0u; xhci_index < DUCK_XHCI_MAX_CONTROLLERS; ++xhci_index) {
        if (pci_runtime.xhci.controllers[xhci_index].state == DUCK_XHCI_HALTED)
            ++native_services_context.xhci_halted_count;
    }
    serial_write("[pci] discovered=");
    serial_write_dec(pci_runtime.binding.discovered);
    serial_write(", bound=");
    serial_write_dec(pci_runtime.binding.bound);
    serial_write(", unbound=");
    serial_write_dec(pci_runtime.binding.unbound);
    serial_write(", failed=");
    serial_write_dec(pci_runtime.binding.failed);
    serial_write("\n");
    record_boot("device-registry", pci_status == DUCK_NATIVE_PCI_OK
                    ? DUCK_BOOT_COMPLETED : DUCK_BOOT_FAILED,
                pci_status == DUCK_NATIVE_PCI_OK
                    ? DUCK_BOOT_INFO : DUCK_BOOT_ERROR,
                trace_time++, "PCI discovery and static bridge-driver binding finished");

    record_boot("early-kernel", DUCK_BOOT_COMPLETED, DUCK_BOOT_INFO, trace_time++,
                "early kernel stage complete");
    native_services_context.logical_uptime_ticks = trace_time;
    native_services_context.kernel_ready = 1u;
    (void)duck_service_register(&kernel_service_registry, 1u, "memory", DUCK_SERVICE_READY, trace_time);
    (void)duck_service_register(&kernel_service_registry, 2u, "heap", DUCK_SERVICE_READY, trace_time);
    (void)duck_service_register(&kernel_service_registry, 3u, "vfs", DUCK_SERVICE_READY, trace_time);
    (void)duck_service_register(&kernel_service_registry, 4u, "process", DUCK_SERVICE_READY, trace_time);
    (void)duck_service_register(&kernel_service_registry, 5u, "security", DUCK_SERVICE_READY, trace_time);
    (void)duck_service_register(&kernel_service_registry, 6u, "pci-driver-binding",
        pci_status == DUCK_NATIVE_PCI_OK ? DUCK_SERVICE_READY : DUCK_SERVICE_DEGRADED, trace_time);
    (void)duck_service_register(&kernel_service_registry, 7u, "acpi-firmware",
        native_services_context.acpi_rsdp_valid != 0u
            ? DUCK_SERVICE_READY : DUCK_SERVICE_DEGRADED, trace_time);
    (void)duck_service_register(&kernel_service_registry, 8u, "xhci-controller-probe",
        pci_runtime.xhci.count != 0u
            ? DUCK_SERVICE_READY : DUCK_SERVICE_DEGRADED, trace_time);
    (void)duck_service_register(&kernel_service_registry, 9u, "usb-enumeration",
        DUCK_SERVICE_DEGRADED, trace_time);
    (void)duck_service_register(&kernel_service_registry, 10u, "network",
        DUCK_SERVICE_DEGRADED, trace_time);
    (void)duck_service_register(&kernel_service_registry, 11u, "block-storage",
        DUCK_SERVICE_DEGRADED, trace_time);
    (void)duck_service_register(&kernel_service_registry, 12u, "power-hardware",
        DUCK_SERVICE_DEGRADED, trace_time);
    (void)duck_service_register(&kernel_service_registry, 13u, "recovery-inspection",
        native_services_context.initramfs_validated != 0u
            ? DUCK_SERVICE_READY : DUCK_SERVICE_DEGRADED, trace_time);
    native_services_context.service_registry = &kernel_service_registry;
    serial_write("[process] starting cooperative native scheduler\\n");
    duckos_scheduler_run();
    DuckOsMemoryStats post_memory_stats = duckos_memory_stats();
    DuckOsHeapStats post_heap_stats = duckos_heap_stats();
    DuckOsVfsStats post_vfs_stats;
    duckos_vfs_get_stats(&post_vfs_stats);
    native_services_context.memory_total_pages = post_memory_stats.total_pages;
    native_services_context.memory_free_pages = post_memory_stats.free_pages;
    native_services_context.memory_used_pages = post_memory_stats.used_pages;
    native_services_context.memory_total_bytes =
        post_memory_stats.total_pages * DUCKOS_PAGE_SIZE;
    native_services_context.memory_available_bytes =
        post_memory_stats.free_pages * DUCKOS_PAGE_SIZE;
    native_services_context.heap_allocations = post_heap_stats.allocations;
    native_services_context.heap_allocated_bytes = post_heap_stats.allocated_bytes;
    native_services_context.heap_peak_allocated_bytes = post_heap_stats.peak_allocated_bytes;
    native_services_context.vfs_node_count = post_vfs_stats.node_count;
    native_services_context.vfs_descriptor_count = post_vfs_stats.descriptor_count;
    native_services_context.vfs_used_bytes = post_vfs_stats.used_bytes;
    native_services_context.vfs_capacity_bytes = post_vfs_stats.capacity_bytes;
    native_services_context.vfs_empty_files = post_vfs_stats.empty_files;
    native_services_context.process_count = duckos_process_count();
    native_services_context.process_current_id = duckos_process_current_id();
    native_services_context.security_event_count = duckos_kernel_security_event_count();
    serial_write("[native-services] live kernel health query: ");
    DuckNativeServiceRequest health_request = {0};
    DuckNativeServiceResponse health_response = {0};
    health_request.abi_version = DUCK_NATIVE_SERVICE_ABI_VERSION;
    health_request.service_id = 283u;
    health_request.principal_id = 1u;
    health_request.principal_generation = 1u;
    health_request.action = DUCK_NATIVE_ACTION_QUERY;
    health_request.capabilities = DUCK_NATIVE_CAP_OBSERVE(DUCK_NATIVE_GROUP_DIAGNOSTICS);
    const DuckNativeServiceStatus health_status = duck_native_service_call(
        &native_services_context, &health_request, &health_response
    );
    if (health_status == DUCK_NATIVE_STATUS_OK) {
        serial_write("boot_failures=");
        serial_write_dec(health_response.value0);
        serial_write(", registered_device_records=");
        serial_write_dec(health_response.value1);
        serial_write("\n");
    } else {
        serial_write(duck_native_service_status_name(health_status));
        serial_write("\n");
    }
    serial_write("[boot] early kernel stage complete; scheduler and userspace are not implemented yet\n");
    halt_forever();
}
