#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdnoreturn.h>

#include "../../../include/duck/limine_abi.h"

#include "duck_cpu.h"
#include "serial.h"
#include "initramfs.h"
#include "security_api.h"
#include "resource_governor.h"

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

static void draw_boot_screen(void)
{
    if (framebuffer_request.response == NULL ||
        framebuffer_request.response->framebuffer_count == 0U) {
        serial_write("[video] no framebuffer supplied\n");
        return;
    }

    struct limine_framebuffer *fb =
        framebuffer_request.response->framebuffers[0];
    if (fb == NULL || fb->memory_model != LIMINE_FRAMEBUFFER_RGB ||
        fb->bpp != 32U || fb->address == NULL ||
        fb->pitch < fb->width * sizeof(uint32_t)) {
        serial_write("[video] unsupported framebuffer layout\n");
        return;
    }

    volatile uint32_t *pixels = fb->address;
    const uint64_t stride = fb->pitch / sizeof(uint32_t);
    for (uint64_t y = 0U; y < fb->height; ++y) {
        for (uint64_t x = 0U; x < fb->width; ++x) {
            const uint8_t red = (uint8_t)(7U + (x * 7U / (fb->width + 1U)));
            const uint8_t green = (uint8_t)(18U + (y * 11U / (fb->height + 1U)));
            const uint8_t blue = (uint8_t)(31U + ((x + y) * 17U /
                (fb->width + fb->height + 1U)));
            const uint32_t rmax = (1U << fb->red_mask_size) - 1U;
            const uint32_t gmax = (1U << fb->green_mask_size) - 1U;
            const uint32_t bmax = (1U << fb->blue_mask_size) - 1U;
            const uint32_t pixel =
                (((uint32_t)red * rmax / 255U) << fb->red_mask_shift) |
                (((uint32_t)green * gmax / 255U) << fb->green_mask_shift) |
                (((uint32_t)blue * bmax / 255U) << fb->blue_mask_shift);
            pixels[y * stride + x] = pixel;
        }
    }
    serial_write("[video] boot framebuffer painted\n");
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
    serial_write("\nDAK x86-64 kernel bring-up\n");
    serial_write("[security] native BAV event/risk core initialized; sensor hooks pending\n");
    serial_write("----------------------\n");

    if (!LIMINE_BASE_REVISION_SUPPORTED(limine_base_revision)) {
        serial_write("[boot] unsupported Limine base revision\n");
        cycle_sentinel_record(1u, DAK_CYCLE_EVENT_INTEGRITY_FAILURE, 1000u);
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

    const uint64_t usable_memory_bytes = report_memory_map();
    initialize_resource_governor(usable_memory_bytes);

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
            uint64_t entry_count = 0U;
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

    draw_boot_screen();
    serial_write("[boot] early kernel stage complete; scheduler and userspace are not implemented yet\n");
    halt_forever();
}
