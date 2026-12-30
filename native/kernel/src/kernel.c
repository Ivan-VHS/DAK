#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdnoreturn.h>

#include "../../../include/duck/limine_abi.h"

#include "serial.h"
#include "initramfs.h"
#include "security_api.h"
#include "cycle_sentinel.h"
#include "mora_visual_profile.h"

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
static volatile struct limine_module_request module_request = {
    .id = LIMINE_MODULE_REQUEST_ID,
    .revision = 0
};

__attribute__((used, section(".limine_requests_end")))
static volatile uint64_t limine_requests_end[] = LIMINE_REQUESTS_END_MARKER;

static dak_cycle_sentinel cycle_sentinel;
static uint64_t cycle_sentinel_logical_tick;
static duck_boot_trace boot_trace;
static duck_device_registry device_registry;
static DakDesktopRegistry desktop_services;

static noreturn void halt_forever(void)
{
    __asm__ volatile ("cli");
    for (;;) __asm__ volatile ("hlt");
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

static uint32_t framebuffer_channel(uint32_t channel, uint8_t mask_size, uint8_t mask_shift)
{
    const uint32_t maximum = (UINT32_C(1) << mask_size) - UINT32_C(1);
    return ((channel * maximum) / UINT32_C(255)) << mask_shift;
}

static uint32_t framebuffer_pack_color(const struct limine_framebuffer *fb, uint32_t color)
{
    return framebuffer_channel((color >> 16U) & UINT32_C(0xFF),
                               fb->red_mask_size, fb->red_mask_shift)
        | framebuffer_channel((color >> 8U) & UINT32_C(0xFF),
                              fb->green_mask_size, fb->green_mask_shift)
        | framebuffer_channel(color & UINT32_C(0xFF),
                              fb->blue_mask_size, fb->blue_mask_shift);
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
static uint64_t report_memory_map(void)
{
    if (memmap_request.response == NULL ||
        memmap_request.response->entries == NULL) {
        serial_write("[memory] memory map unavailable\n");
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
    duck_boot_trace_init(&boot_trace);
    duck_device_registry_init(&device_registry);
    if (dak_desktop_registry_init(&desktop_services) != DAK_DESKTOP_STATUS_OK) {
        serial_write("[desktop] service registry initialization failed\n");
        halt_forever();
    }
    record_boot("kernel", DUCK_BOOT_STARTED, DUCK_BOOT_INFO, trace_time++,
                "early kernel entry reached");

    duckos_kernel_security_init();
    serial_write("\nDAK kernel bring-up\n");
    if (dak_cycle_sentinel_init(&cycle_sentinel) == DAK_CYCLE_STATUS_OK) {
        cycle_sentinel_record(0u, DAK_CYCLE_EVENT_BOOT, 0u);
        serial_write("[cycle-sentinel] passive bounded journal initialized\n");
    } else {
        serial_write("[cycle-sentinel] initialization failed; no policy decisions available\n");
    }
    serial_write("\nDAK kernel bring-up\n");
    serial_write("[security] native BAV event/risk core initialised; sensor hooks pending\n");
    serial_write("----------------------\n");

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
    usable_memory_bytes = report_memory_map();
    initialize_resource_governor(usable_memory_bytes);
    if (memmap_request.response != NULL &&
        memmap_request.response->entries != NULL) {
        record_boot("memory-map", DUCK_BOOT_COMPLETED, DUCK_BOOT_INFO, trace_time++,
                    "memory map inspected");
    } else {
        record_boot("memory-map", DUCK_BOOT_FAILED, DUCK_BOOT_ERROR, trace_time++,
                    "memory map unavailable");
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

    draw_boot_screen();
    initialize_desktop_state();

    record_boot("device-registry", DUCK_BOOT_STARTED, DUCK_BOOT_INFO, trace_time++,
                "fixed-capacity device registry initialized");
    record_boot("device-registry", DUCK_BOOT_COMPLETED, DUCK_BOOT_INFO, trace_time++,
                "device registry ready for platform enumeration");

    record_boot("early-kernel", DUCK_BOOT_COMPLETED, DUCK_BOOT_INFO, trace_time++,
                "early kernel stage complete");
    serial_write("[boot] early kernel stage complete; scheduler and userspace are not implemented yet\n");
    halt_forever();
}
